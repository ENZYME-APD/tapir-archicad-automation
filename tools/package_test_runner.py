"""Packs the community test runner into TapirTestRunner.zip, the download of the website's guide.

The guide (docs/test/index.html, https://archicad-api.com/test/) links to this zip so testers need
not download the whole repository. .github/workflows/site_data.yml writes it from main and publishes
it on the site-data branch (never in a release: the releases are what Windows and virus scanners
judge Tapir by, and this tool installs untested pull request builds).

The zip holds the files of tools/community-test-runner/ at its top, without the tests and caches,
so Windows' Extract All makes one folder of it, named after the zip. It is the same bytes for the
same files (fixed dates and order), so the daily run commits nothing when the runner did not change.
It adds a VERSION file: the date and commit of the runner's last change (git), e.g.
"2026-12-02 (98019b9)", which the runner shows in its window, with --version and under every result
it posts. Standard library only.

    python tools/package_test_runner.py --out TapirTestRunner.zip
"""

import argparse
import os
import subprocess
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
            if name.startswith ('.') or name.endswith ('.pyc') or (folder == runnerDir and name == 'VERSION'):
                continue
            files.append (os.path.relpath (os.path.join (folder, name), runnerDir).replace (os.sep, '/'))
    return sorted (files)


def RunnerVersion (runnerDir):
    """ The date and commit of the runner folder's last change, "2026-12-02 (98019b9)"; None without git. """
    try:
        out = subprocess.run (['git', 'log', '-1', '--format=%cs %H', '--', '.'], cwd=runnerDir,
                              capture_output=True, text=True, timeout=60)
    except (OSError, subprocess.SubprocessError):
        return None
    date, _, commit = out.stdout.strip ().partition (' ')
    return '{} ({})'.format (date, commit[:7]) if out.returncode == 0 and commit else None


def WriteZip (runnerDir, outPath, version=None):
    files = RunnerFiles (runnerDir)
    with zipfile.ZipFile (outPath, 'w', zipfile.ZIP_DEFLATED) as archive:
        if version:
            info = zipfile.ZipInfo ('VERSION', DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            archive.writestr (info, version + '\n')
        for relative in files:
            info = zipfile.ZipInfo (relative, DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            # A .command file is the macOS launcher: Finder runs it only when it is executable.
            info.external_attr = (0o755 if relative.endswith ('.command') else 0o644) << 16
            with open (os.path.join (runnerDir, relative), 'rb') as file:
                archive.writestr (info, file.read ())
    return files


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--out', required=True, help='the zip to write')
    parser.add_argument ('--runner-dir', default=RUNNER_DIR, help=argparse.SUPPRESS)
    args = parser.parse_args ()
    version = RunnerVersion (args.runner_dir)
    if version is None:
        print ('error: no git history for the runner folder, so no VERSION (the checkout needs its history)', file=sys.stderr)
        return 1
    files = WriteZip (args.runner_dir, args.out, version)
    if 'tapir_test_runner.py' not in files or 'Start Tapir Test Runner.bat' not in files:
        print ('error: the runner folder has no tapir_test_runner.py or Start Tapir Test Runner.bat', file=sys.stderr)
        return 1
    print ('{} files written to {}, version {}'.format (len (files), args.out, version))
    return 0


if __name__ == '__main__':
    sys.exit (main ())
