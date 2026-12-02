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

    def test_the_real_runner_folder_has_what_the_guide_starts (self):
        files = package_test_runner.RunnerFiles (package_test_runner.RUNNER_DIR)
        self.assertIn ('Start Tapir Test Runner.bat', files)
        self.assertIn ('tapir_test_runner.py', files)
        self.assertIn ('runner_gui.py', files)
        self.assertFalse ([f for f in files if f.startswith ('tests/')])


if __name__ == '__main__':
    unittest.main ()
