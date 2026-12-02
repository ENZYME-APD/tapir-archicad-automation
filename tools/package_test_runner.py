"""Packs the community test runner into TapirTestRunner.zip, the download of the website's guide.

The guide (docs/test/index.html, https://archicad-api.com/test/) links to this zip so testers need
not download the whole repository. .github/workflows/site_data.yml writes it from main and publishes
it on the site-data branch (never in a release: the releases are what Windows and virus scanners
judge Tapir by, and this tool installs untested pull request builds).

The zip holds the files of tools/community-test-runner/ at its top, without the tests and caches,
so Windows' Extract All makes one folder of it, named after the zip. It is the same bytes for the
same files (fixed dates and order), so the daily run commits nothing when the runner did not change. Standard library only.

    python tools/package_test_runner.py --out TapirTestRunner.zip
"""

import argparse
import os
import sys
import zipfile

RUNNER_DIR = os.path.join (os.path.dirname (os.path.abspath (__file__)), 'community-test-runner')
LEFT_OUT = {'tests', '__pycache__'}
DATE = (2026, 1, 1, 0, 0, 0)


def RunnerFiles (runnerDir):
    """ The runner's files, as paths relative to its folder with / separators, sorted. """
    files = []
    for folder, subfolders, names in os.walk (runnerDir):
        subfolders[:] = sorted (s for s in subfolders if s not in LEFT_OUT and not s.startswith ('.'))
        for name in names:
            if name.startswith ('.') or name.endswith ('.pyc'):
                continue
            files.append (os.path.relpath (os.path.join (folder, name), runnerDir).replace (os.sep, '/'))
    return sorted (files)


def WriteZip (runnerDir, outPath):
    files = RunnerFiles (runnerDir)
    with zipfile.ZipFile (outPath, 'w', zipfile.ZIP_DEFLATED) as archive:
        for relative in files:
            info = zipfile.ZipInfo (relative, DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open (os.path.join (runnerDir, relative), 'rb') as file:
                archive.writestr (info, file.read ())
    return files


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--out', required=True, help='the zip to write')
    parser.add_argument ('--runner-dir', default=RUNNER_DIR, help=argparse.SUPPRESS)
    args = parser.parse_args ()
    files = WriteZip (args.runner_dir, args.out)
    if 'tapir_test_runner.py' not in files or 'Start Tapir Test Runner.bat' not in files:
        print ('error: the runner folder has no tapir_test_runner.py or Start Tapir Test Runner.bat', file=sys.stderr)
        return 1
    print ('{} files written to {}'.format (len (files), args.out))
    return 0


if __name__ == '__main__':
    sys.exit (main ())
