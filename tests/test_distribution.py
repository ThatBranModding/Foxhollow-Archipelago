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

    def test_release_separates_mod_and_apworld_and_keeps_bundled_licenses(self):
        for platform in package.PLATFORMS:
            with self.subTest(platform=platform), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                suffix = "dll" if platform == "windows-amd64" else "so"
                executable = "sfa-client.exe" if platform == "windows-amd64" else "sfa-client"
                files = {
                    "foxhollow-compatibility.json": "{}",
                    "versions.json": '{"native":"1.2.3","apworld":"4.5.6"}',
                    "native/mod.json": '{"compatibility":{"port":{"min":"1.0.22"}}}',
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
                self.assertEqual({path.suffix for path in outputs}, {".zip", ".apworld"})
                self.assertEqual(len(outputs), 2)
                self.assertEqual([path.name for path in outputs if path.suffix == ".apworld"], ["sfa.apworld"])
                with zipfile.ZipFile(root / "dist/sfa.apworld") as world_archive:
                    self.assertIn("sfa/__init__.py", world_archive.namelist())
                    self.assertIn("sfa/LICENSE", world_archive.namelist())
                mod_zip = next(path for path in outputs if path.suffix == ".zip")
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
                        archive.read("sfa-archipelago/licenses/LICENSE"), b"mod license"
                    )
                    self.assertIn("sfa-archipelago/assets/ap-color.rgba8", names)
                    for name in (
                        "Archipelago-LICENSE",
                        "Foxhollow-LICENSE",
                        "THIRD-PARTY-NOTICES.md",
                        "Archipelago-artwork-LICENSE.txt",
                    ):
                        self.assertIn(f"sfa-archipelago/licenses/{name}", names)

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
        self.assertEqual(len(uploads), 2)
        for step in uploads:
            self.assertEqual(step["uses"], "actions/upload-artifact@v7")
            self.assertEqual(step["with"]["archive"], "false")
            self.assertEqual(step["with"]["if-no-files-found"], "error")
        world = next(step for step in uploads if step["with"]["path"].endswith(".apworld"))
        self.assertEqual(world["if"], "matrix.platform == 'windows-amd64'")
        self.assertEqual(workflow["on"]["release"]["types"], ["published"])
        release = workflow["jobs"]["release"]
        self.assertEqual(release["needs"], "build")
        self.assertEqual(release["permissions"]["contents"], "write")
        download = next(step for step in release["steps"] if "uses" in step)
        self.assertEqual(download["uses"], "actions/download-artifact@v8")
        self.assertEqual(download["with"]["merge-multiple"], "true")
        command = next(step["run"] for step in release["steps"] if "run" in step)
        arguments = shlex.split(command)
        self.assertEqual(arguments[:3], ["gh", "release", "upload"])
        self.assertIn("dist/foxhollow-archipelago-*.zip", arguments)
        self.assertIn("dist/sfa.apworld", arguments)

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
