import ast
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import tokenize
import unittest
import zipfile
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import package
from package import build_apworld, validate_package_members


class DistributionTests(unittest.TestCase):
    def test_runtime_version_matches_release_metadata(self):
        import json

        runtime = ROOT / "build/client-runtime"
        environment = dict(os.environ, PYTHONPATH=str(runtime), SKIP_REQUIREMENTS_UPDATE="1")
        expected = json.loads((ROOT / "versions.json").read_text())["archipelago_runtime"]
        code = f"import Utils; assert Utils.__version__ == {expected!r}, Utils.__version__"
        subprocess.run([sys.executable, "-c", code], env=environment, check=True)
        manifest = json.loads((ROOT / "worlds/sfa/archipelago.json").read_text())
        self.assertEqual(manifest["minimum_ap_version"], expected)

    def test_secure_websocket_context_has_a_trusted_certificate_bundle(self):
        runtime = ROOT / "build/client-runtime"
        environment = dict(os.environ, PYTHONPATH=str(runtime), SKIP_REQUIREMENTS_UPDATE="1")
        code = """
import ssl
from pathlib import Path
import certifi
from CommonClient import get_ssl_context
context = get_ssl_context()
assert context.verify_mode == ssl.CERT_REQUIRED
assert context.check_hostname
assert Path(certifi.where()).is_file()
"""
        subprocess.run([sys.executable, "-c", code], env=environment, check=True)

    def test_client_cache_dependency_is_available_on_every_platform(self):
        runtime = ROOT / "build/client-runtime"
        environment = dict(os.environ, PYTHONPATH=str(runtime), SKIP_REQUIREMENTS_UPDATE="1")
        code = """
from pathlib import Path
import Utils
import platformdirs.macos
import platformdirs.unix
import platformdirs.windows

path = Path(Utils.cache_path("common.json"))
assert path.is_absolute() and path.name == "common.json", path
"""
        result = subprocess.run(
            [sys.executable, "-c", code],
            env=environment,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=30,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_native_tests_run_without_interactive_dependency_updates(self):
        environment = dict(os.environ)
        environment.pop("SKIP_REQUIREMENTS_UPDATE", None)
        code = """
import builtins
import sys
import unittest

original_import = builtins.__import__

def guarded_import(name, *args, **kwargs):
    if name == "pkg_resources":
        raise ModuleNotFoundError(name)
    return original_import(name, *args, **kwargs)

builtins.__import__ = guarded_import
suite = unittest.TestLoader().discover("tests", pattern="test_native_runtime.py")
result = unittest.TextTestRunner().run(suite)
sys.exit(not result.wasSuccessful())
"""
        result = subprocess.run(
            [sys.executable, "-c", code],
            cwd=ROOT,
            env=environment,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=30,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_macos_python_libraries_are_allowed_but_mod_dylib_is_rejected(self):
        validate_package_members(
            [
                "sfa-archipelago/lib/macos-arm64/mod.so",
                "sfa-archipelago/client/_internal/Python.framework/Versions/3.12/Python",
                "sfa-archipelago/client/_internal/libcrypto.3.dylib",
                "sfa-archipelago/client/sfa-client",
            ]
        )
        with self.assertRaises(ValueError):
            validate_package_members(["sfa-archipelago/lib/macos-arm64/mod.dylib"])
        with self.assertRaises(ValueError):
            validate_package_members(["lib/macos-arm64/mod.dylib"])

    def test_private_files_are_rejected_on_every_platform(self):
        for name in ("AGENTS.md", "CONTRIBUTING.md", "game.iso", "progress.apsave"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                validate_package_members([name])

    def test_apworld_registers_world_without_launcher_client(self):
        runtime = ROOT / "build/client-runtime"
        environment = dict(
            os.environ,
            PYTHONPATH=os.pathsep.join(filter(None, (str(runtime), os.environ.get("PYTHONPATH")))),
            SKIP_REQUIREMENTS_UPDATE="1",
        )
        code = (
            "from worlds.AutoWorld import AutoWorldRegister; "
            "from worlds.LauncherComponents import components; "
            "import worlds.sfa; "
            "assert 'Star Fox Adventures' in AutoWorldRegister.world_types; "
            "assert not any(c.display_name == 'Star Fox Adventures Client' for c in components)"
        )
        subprocess.run([sys.executable, "-c", code], env=environment, check=True)

    def test_platform_build_inputs_keep_clients_and_licenses_separate(self):
        for platform in package.PLATFORMS:
            with self.subTest(platform=platform), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                suffix = "dll" if platform == "windows-amd64" else "so"
                executable = "sfa-client.exe" if platform == "windows-amd64" else "sfa-client"
                files = {
                    "foxhollow-compatibility.json": "{}",
                    "versions.json": '{"native":"1.2.3","apworld":"4.5.6"}',
                    "native/mod.json": '{"id":"com.thatbran.sfa-archipelago","version":"1.2.3","compatibility":{"port":{"min":"1.0.22"}}}',
                    f"build/native/sfa-archipelago/lib/{platform}/mod.{suffix}": "native fixture",
                    f"build/client-dist/sfa-client/{executable}": "client fixture",
                    "worlds/sfa/__init__.py": "",
                    "worlds/sfa/LICENSE": "world license",
                    "LICENSE": "mod license",
                    "THIRD-PARTY-NOTICES.md": "third-party notice",
                    "native/FOXHOLLOW-LICENSE": "foxhollow license",
                    "native/assets/LICENSE.txt": "archipelago artwork license",
                    "native/assets/ap-color.rgba8": "artwork fixture",
                    "native/assets/dim-return-pad.patch": "terrain fixture",
                    "client/runtime/LICENSE": "archipelago license",
                }
                for name, text in files.items():
                    target = root / name
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_text(text)
                with patch.object(package, "ROOT", root), patch.object(
                    package, "check_manifests"
                ), patch.object(package, "collect_python_licenses"), patch.object(
                    sys, "argv", ["package.py", "--platform", platform]
                ):
                    package.main()
                outputs = list((root / "dist").iterdir())
                self.assertEqual([path.name for path in outputs], ["sfa.apworld"])
                with zipfile.ZipFile(root / "dist/sfa.apworld") as world_archive:
                    self.assertIn("sfa/__init__.py", world_archive.namelist())
                    self.assertIn("sfa/LICENSE", world_archive.namelist())
                mod_zip = root / "build/parts" / f"{platform}.zip"
                with zipfile.ZipFile(mod_zip) as archive:
                    names = archive.namelist()
                    self.assertEqual(
                        {name.split("/")[0] for name in names}, {"sfa-archipelago"}
                    )
                    self.assertEqual(
                        [name for name in names if name.endswith(".apworld")],
                        [],
                    )
                    self.assertIn(f"sfa-archipelago/lib/{platform}/mod.{suffix}", names)
                    self.assertEqual(
                        archive.read(f"sfa-archipelago/licenses/{platform}/LICENSE"), b"mod license"
                    )
                    self.assertIn("sfa-archipelago/assets/ap-color.rgba8", names)
                    for name in (
                        "Archipelago-LICENSE",
                        "Foxhollow-LICENSE",
                        "THIRD-PARTY-NOTICES.md",
                        "Archipelago-artwork-LICENSE.txt",
                    ):
                        self.assertIn(f"sfa-archipelago/licenses/{platform}/{name}", names)

    def test_mod_archives_reject_embedded_apworld_files(self):
        with self.assertRaises(ValueError):
            validate_package_members(["Archipelago/sfa.apworld"])

    def test_workflow_uploads_files_directly_and_releases_them_separately(self):
        import shlex
        import yaml

        workflow = yaml.load(
            (ROOT / ".github/workflows/build.yml").read_text(), Loader=yaml.BaseLoader
        )
        build = workflow["jobs"]["build"]
        self.assertEqual(
            {entry["platform"] for entry in build["strategy"]["matrix"]["include"]},
            set(package.PLATFORMS),
        )
        uploads = [
            step for step in build["steps"]
            if step.get("uses", "").startswith("actions/upload-artifact@")
        ]
        self.assertEqual(len(uploads), 1)
        for step in uploads:
            self.assertEqual(step["uses"], "actions/upload-artifact@v7")
            self.assertEqual(step["with"]["archive"], "false")
            self.assertEqual(step["with"]["if-no-files-found"], "error")
        self.assertEqual(workflow["on"]["release"]["types"], ["published"])
        release = workflow["jobs"]["release"]
        self.assertEqual(release["needs"], "bundle")
        self.assertEqual(release["permissions"]["contents"], "write")
        bundle = workflow["jobs"]["bundle"]
        self.assertEqual(bundle["needs"], "build")
        self.assertTrue(any(step.get("run") == "python tools/package.py --assemble" for step in bundle["steps"]))
        upload = next(step for step in bundle["steps"] if step.get("uses", "").startswith("actions/upload-artifact@"))
        self.assertEqual(upload["with"]["archive"], "false")
        bundle_uploads = [step for step in bundle["steps"] if step.get("uses", "").startswith("actions/upload-artifact@")]
        self.assertEqual({step["with"]["path"] for step in bundle_uploads}, {"dist/foxhollow-archipelago-*.fox", "dist/foxhollow-archipelago-*.zip", "dist/sfa.apworld"})
        self.assertTrue(all(step["with"]["archive"] == "false" for step in bundle_uploads))
        self.assertEqual(bundle["permissions"]["actions"], "write")
        cleanup = next(step for step in bundle["steps"] if step.get("uses", "").startswith("actions/github-script@"))
        self.assertIn("run_id: context.runId", cleanup["with"]["script"])
        self.assertIn("names.has(artifact.name)", cleanup["with"]["script"])
        self.assertIn("deleteArtifact", cleanup["with"]["script"])
        download = next(step for step in release["steps"] if "uses" in step)
        self.assertEqual(download["uses"], "actions/download-artifact@v8")
        self.assertEqual(download["with"]["merge-multiple"], "true")
        command = next(step["run"] for step in release["steps"] if "run" in step)
        arguments = shlex.split(command)
        self.assertEqual(arguments[:3], ["gh", "release", "upload"])
        self.assertIn("dist/foxhollow-archipelago-*.fox", arguments)
        self.assertIn("dist/foxhollow-archipelago-*.zip", arguments)
        self.assertIn("dist/sfa.apworld", arguments)

    def test_workflow_preserves_uploaded_archives_during_download(self):
        import yaml

        workflow = yaml.load(
            (ROOT / ".github/workflows/build.yml").read_text(), Loader=yaml.BaseLoader
        )
        for job_name in ("bundle", "release"):
            downloads = [
                step for step in workflow["jobs"][job_name]["steps"]
                if step.get("uses", "").startswith("actions/download-artifact@")
            ]
            self.assertTrue(downloads)
            for step in downloads:
                with self.subTest(job=job_name, step=step["name"]):
                    self.assertEqual(step["with"].get("skip-decompress"), "true")

    def make_universal_inputs(self, root):
        parts = root / "parts"
        parts.mkdir()
        for platform in package.PLATFORMS:
            suffix = "dll" if platform == "windows-amd64" else "so"
            executable = "sfa-client.exe" if platform == "windows-amd64" else "sfa-client"
            files = {
                "sfa-archipelago/mod.json": json.dumps({"id": "com.thatbran.sfa-archipelago", "version": "1.0.0"}).encode(),
                "sfa-archipelago/assets/shared.bin": b"shared asset",
                f"sfa-archipelago/lib/{platform}/mod.{suffix}": platform.encode(),
                f"sfa-archipelago/client/{platform}/{executable}": platform.encode(),
                f"sfa-archipelago/licenses/{platform}/LICENSE": platform.encode(),
            }
            with zipfile.ZipFile(parts / f"{platform}.zip", "w") as archive:
                for name, data in files.items():
                    info = zipfile.ZipInfo(name)
                    info.external_attr = 0o100755 << 16
                    archive.writestr(info, data)
        return parts

    def test_universal_mod_contains_all_platforms_and_preserves_executable_permissions(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            parts = self.make_universal_inputs(root)
            output = package.assemble_packages(parts, root / "dist", "1.0.0")
            self.assertEqual(output.name, "foxhollow-archipelago-1.0.0.fox")
            with zipfile.ZipFile(output) as archive:
                self.assertEqual({name.split("/")[0] for name in archive.namelist()}, {"mod.json", "lib", "client", "licenses", "assets"})
                self.assertEqual(archive.namelist().count("mod.json"), 1)
                manifest = json.loads(archive.read("mod.json"))
                self.assertEqual(manifest["id"], "com.thatbran.sfa-archipelago")
                self.assertFalse(any(name.endswith(".apworld") for name in archive.namelist()))
                for platform in package.PLATFORMS:
                    suffix = "dll" if platform == "windows-amd64" else "so"
                    executable = "sfa-client.exe" if platform == "windows-amd64" else "sfa-client"
                    self.assertIn(f"lib/{platform}/mod.{suffix}", archive.namelist())
                    name = f"client/{platform}/{executable}"
                    self.assertEqual(archive.read(name), platform.encode())
                    self.assertEqual((archive.getinfo(name).external_attr >> 16) & 0o777, 0o755)
            with zipfile.ZipFile(output) as fox, zipfile.ZipFile(output.with_suffix(".zip")) as archive:
                self.assertIsNone(archive.testzip())
                self.assertEqual({name.split("/")[0] for name in archive.namelist()}, {"sfa-archipelago"})
                self.assertEqual(set(archive.namelist()), {f"sfa-archipelago/{name}" for name in fox.namelist()})
                for name in fox.namelist():
                    target = f"sfa-archipelago/{name}"
                    self.assertEqual(archive.read(target), fox.read(name))
                    self.assertEqual(archive.getinfo(target).external_attr, fox.getinfo(name).external_attr)
                self.assertFalse(any(name.endswith(".apworld") for name in archive.namelist()))

    def test_universal_mod_accepts_equivalent_manifest_formatting(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            parts = self.make_universal_inputs(root)
            for platform in package.PLATFORMS:
                target = parts / f"{platform}.zip"
                with zipfile.ZipFile(target) as archive:
                    files = [(member, archive.read(member)) for member in archive.infolist()]
                with zipfile.ZipFile(target, "w") as archive:
                    for member, data in files:
                        if member.filename == "sfa-archipelago/mod.json":
                            manifest = json.loads(data)
                            if platform == "windows-amd64":
                                data = (json.dumps(manifest, indent=2).replace("\n", "\r\n") + "\r\n").encode()
                            elif platform == "linux-amd64":
                                data = (json.dumps(manifest, indent=2) + "\n").encode()
                            else:
                                data = json.dumps(dict(reversed(list(manifest.items())))).encode()
                        archive.writestr(member, data)
            output = package.assemble_packages(parts, root / "dist", "1.0.0")
            with zipfile.ZipFile(output) as archive:
                data = archive.read("mod.json")
                self.assertNotIn(b"\r", data)
                self.assertEqual(json.loads(data), {"id": "com.thatbran.sfa-archipelago", "version": "1.0.0"})
                for platform in ("linux-amd64", "macos-arm64"):
                    info = archive.getinfo(f"client/{platform}/sfa-client")
                    self.assertEqual((info.external_attr >> 16) & 0o777, 0o755)

    def test_universal_mod_rejects_missing_mismatched_or_conflicting_inputs(self):
        for scenario in ("missing", "version", "manifest", "shared", "traversal", "wrong_platform"):
            with self.subTest(scenario=scenario), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                parts = self.make_universal_inputs(root)
                target = parts / "macos-arm64.zip"
                if scenario == "missing":
                    target.unlink()
                    with self.assertRaises(FileNotFoundError):
                        package.assemble_packages(parts, root / "dist", "1.0.0")
                    continue
                with zipfile.ZipFile(target) as archive:
                    files = {name: archive.read(name) for name in archive.namelist()}
                if scenario == "version":
                    files["sfa-archipelago/mod.json"] = b'{"id":"com.thatbran.sfa-archipelago","version":"0.9.0"}'
                elif scenario == "manifest":
                    files["sfa-archipelago/mod.json"] = b'{"id":"com.thatbran.sfa-archipelago","version":"1.0.0","enabled":false}'
                elif scenario == "shared":
                    files["sfa-archipelago/assets/shared.bin"] = b"different asset"
                elif scenario == "traversal":
                    files["../escape"] = b"invalid"
                else:
                    files["sfa-archipelago/client/linux-amd64/sfa-client"] = b"wrong client"
                with zipfile.ZipFile(target, "w") as archive:
                    for name, data in files.items():
                        archive.writestr(name, data)
                with self.assertRaises(ValueError):
                    package.assemble_packages(parts, root / "dist", "1.0.0")

    def test_apworld_archive_contains_only_distribution_sources(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "sfa.apworld"
            build_apworld(output)
            with zipfile.ZipFile(output) as archive:
                self.assertIsNone(archive.testzip())
                self.assertIn("sfa/world.py", archive.namelist())
                from Utils import tuplize_version

                manifest = json.loads(archive.read("sfa/archipelago.json"))
                self.assertEqual(len(tuplize_version(manifest["world_version"])), 3)
                self.assertEqual(manifest["compatible_version"], 8)
                source = archive.read("sfa/__init__.py").decode()
                initializer = ast.parse(source)
                self.assertEqual(len(initializer.body), 1)
                self.assertEqual(initializer.body[0].module, "world")
                self.assertFalse(any("__pycache__" in name for name in archive.namelist()))

    def test_python_sources_have_no_comments(self):
        for directory in ("worlds", "client", "tools", "tests"):
            for path in (ROOT / directory).rglob("*.py"):
                if "__pycache__" in path.parts:
                    continue
                with path.open("rb") as source:
                    comments = [
                        token
                        for token in tokenize.tokenize(source.readline)
                        if token.type == tokenize.COMMENT
                    ]
                self.assertEqual(comments, [], str(path))


if __name__ == "__main__":
    unittest.main()
