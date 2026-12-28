"""Tests of tools/package_test_runner.py, the website's download of the community test runner.

    python -m unittest discover tools/tests
"""

import os
import pathlib
import sys
import tempfile
import unittest
import zipfile

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import package_test_runner  # noqa: E402


class PackageTestRunnerTest (unittest.TestCase):

    def setUp (self):
        self.tmp = tempfile.TemporaryDirectory ()
        self.runner = pathlib.Path (self.tmp.name, 'community-test-runner')
        for relative in ('tapir_test_runner.py', 'Start Tapir Test Runner.bat', 'benchmarks/standard.json',
                         'tests/test_runner.py', '__pycache__/x.pyc', '.hidden'):
            path = self.runner / relative
            path.parent.mkdir (parents=True, exist_ok=True)
            path.write_text (relative)

    def tearDown (self):
        self.tmp.cleanup ()

    def write (self, name):
        out = os.path.join (self.tmp.name, name)
        package_test_runner.WriteZip (str (self.runner), out)
        return out

    def test_the_runner_s_files_are_at_the_top_without_tests_and_caches (self):
        with zipfile.ZipFile (self.write ('a.zip')) as archive:
            self.assertEqual (archive.namelist (), [
                'Start Tapir Test Runner.bat',
                'benchmarks/standard.json',
                'tapir_test_runner.py',
            ])
            self.assertEqual (archive.read ('tapir_test_runner.py'), b'tapir_test_runner.py')

    def test_the_same_files_give_the_same_bytes (self):
        # The daily run commits nothing when the runner did not change.
        first = pathlib.Path (self.write ('a.zip')).read_bytes ()
        os.utime (self.runner / 'tapir_test_runner.py', (0, 0))
        self.assertEqual (pathlib.Path (self.write ('b.zip')).read_bytes (), first)

    def test_the_version_is_written_first (self):
        out = os.path.join (self.tmp.name, 'v.zip')
        package_test_runner.WriteZip (str (self.runner), out, '2026-12-02 (98019b9)')
        with zipfile.ZipFile (out) as archive:
            self.assertEqual (archive.namelist ()[0], 'VERSION')
            self.assertEqual (archive.read ('VERSION'), b'2026-12-02 (98019b9)\n')

    def test_a_version_file_left_in_the_folder_is_not_packed_twice (self):
        (self.runner / 'VERSION').write_text ('old')
        self.assertNotIn ('VERSION', package_test_runner.RunnerFiles (str (self.runner)))

    def test_the_real_runner_has_a_version_from_git (self):
        self.assertRegex (package_test_runner.RunnerVersion (package_test_runner.RUNNER_DIR), r'^\d{4}-\d{2}-\d{2} \([0-9a-f]{7}\)$')

    def test_the_real_runner_folder_has_what_the_guide_starts (self):
        files = package_test_runner.RunnerFiles (package_test_runner.RUNNER_DIR)
        self.assertIn ('Start Tapir Test Runner.bat', files)
        self.assertIn ('Start Tapir Test Runner.command', files)
        self.assertIn ('tapir_test_runner.py', files)
        self.assertIn ('runner_gui.py', files)
        self.assertFalse ([f for f in files if f.startswith ('tests/')])

    def test_the_macos_launcher_is_executable_in_the_zip (self):
        with tempfile.TemporaryDirectory () as folder:
            out = os.path.join (folder, 'runner.zip')
            package_test_runner.WriteZip (package_test_runner.RUNNER_DIR, out)
            with zipfile.ZipFile (out) as archive:
                modes = {i.filename: (i.external_attr >> 16) & 0o777 for i in archive.infolist ()}
        self.assertEqual (modes['Start Tapir Test Runner.command'], 0o755)
        self.assertEqual (modes['tapir_test_runner.py'], 0o644)


if __name__ == '__main__':
    unittest.main ()
