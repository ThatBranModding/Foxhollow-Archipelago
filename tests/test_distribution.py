import ast
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import tokenize
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from package import build_apworld, validate_package_members


class DistributionTests(unittest.TestCase):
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

    def test_apworld_archive_contains_only_distribution_sources(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "sfa.apworld"
            build_apworld(output)
            with zipfile.ZipFile(output) as archive:
                self.assertIsNone(archive.testzip())
                self.assertIn("sfa/world.py", archive.namelist())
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
