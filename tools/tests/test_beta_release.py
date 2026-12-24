"""Tests of tools/beta_release.py: which builds of main become a beta, and which betas are deleted.

    python -m unittest discover tools/tests
"""

import json
import importlib.util
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import beta_release as beta  # noqa: E402

REPO = 'ENZYME-APD/tapir-archicad-automation'
DEVKITS = {'devkits': [{'archicad': 29, 'release': '29.3000'}, {'archicad': 30, 'release': '30.3000'}]}


def release (tag, prerelease=False, draft=False, sha='main', id=1):
    return {'id': id, 'tag_name': tag, 'prerelease': prerelease, 'draft': draft, 'target_commitish': sha}


def beta_of (number, version='3.1.1', **values):
    return release (f'{version}-beta.{number}', prerelease=True, id=number, **values)


def run (**values):
    return dict ({'id': 7, 'path': beta.BUILD_WORKFLOW, 'head_branch': 'main', 'event': 'push', 'conclusion': None,
                  'run_number': 100, 'head_sha': 'a' * 40}, **values)


def job (name, conclusion):
    return {'name': name, 'conclusion': conclusion}


class RunTest (unittest.TestCase):

    def refused (self, *args):
        with self.assertRaises (beta.NotPublished):
            beta.check_run (*args)

    def test_a_green_build_of_main (self):
        beta.check_run (run (), [job ('build_win', 'success'), job ('guardrails', 'skipped'), job ('prune_caches', None)])
        beta.check_run (run (event='workflow_dispatch', conclusion='success'), [])

    def test_never_a_pull_request (self):
        # A fork's pull request can come from a branch named main.
        self.refused (run (event='pull_request'), [])
        self.refused (run (head_branch='claude/issue-1-x', event='workflow_dispatch'), [])
        self.refused (run (path='.github/workflows/other.yml'), [])

    def test_never_a_red_one (self):
        self.refused (run (), [job ('generate_docs', 'failure')])
        self.refused (run (), [job ('build_mac', 'cancelled')])
        self.refused (run (conclusion='cancelled'), [])


class NewerTest (unittest.TestCase):

    def refused (self, *args):
        with self.assertRaises (beta.NotPublished):
            beta.check_newer (*args)

    def test_newer_than_every_beta (self):
        beta.check_newer (run (), '3.1.1', [release ('3.1.0'), beta_of (99)])
        beta.check_newer (run (), '3.1.1', [])
        self.refused (run (), '3.1.1', [beta_of (100)])
        self.refused (run (), '3.1.1', [beta_of (101), beta_of (99)])

    def test_a_commit_once (self):
        self.refused (run (), '3.1.1', [beta_of (99, sha='a' * 40)])

    def test_a_draft_left_behind_does_not_count (self):
        beta.check_newer (run (), '3.1.1', [beta_of (100, draft=True)])
        beta.check_newer (run (), '3.1.1', [release ('3.1.1', draft=True)])

    def test_a_released_version (self):
        self.refused (run (), '3.1.1', [release ('3.1.1')])
        self.refused (run (), '3.1.1', [release ('3.2.0')])
        beta.check_newer (run (), '3.10.0', [release ('3.9.0'), release ('ac-addon-0.1.3')])


class FilesTest (unittest.TestCase):

    def test_every_version_on_both_systems (self):
        expected = beta.expected_files (DEVKITS)
        self.assertEqual (list (expected.values ()), ['TapirAddOn_AC29_Win.apx', 'TapirAddOn_AC29_Mac.zip',
                                                      'TapirAddOn_AC30_Win.apx', 'TapirAddOn_AC30_Mac.zip'])
        there = [{'name': name, 'expired': False} for name in expected]
        beta.check_artifacts (there, expected)
        for artifacts in ([], there[:-1], there[:-1] + [dict (there[-1], expired=True)]):
            with self.assertRaises (beta.NotPublished):
                beta.check_artifacts (artifacts, expected)

    def test_the_names_are_the_build_checks (self):
        workflow = (TOOLS.parent / beta.BUILD_WORKFLOW).read_text (encoding='utf-8')
        for artifact, name in beta.expected_files ({'devkits': [{'archicad': '${{ matrix.params.acVersion }}'}]}).items ():
            self.assertIn (f'name: {artifact}\n', workflow)
            self.assertIn (f'/{name}\n', workflow)


class PublishTest (unittest.TestCase):
    """publish and prune against a GitHub that only records what it is told."""

    def setUp (self):
        self.calls = []
        self.releases = [release ('3.1.0'), beta_of (98, sha='b' * 40), beta_of (97), beta_of (99, draft=True)]

    def gh (self, *args):
        path = args[-1]
        if args[:2] == ('run', 'download'):
            for artifact, name in beta.expected_files (DEVKITS).items ():
                if artifact.endswith ('Mac'):
                    continue
                file = pathlib.Path (path, artifact, name)
                file.parent.mkdir ()
                file.write_text ('add-on')
            return ''
        if args[0] == 'release' or 'DELETE' in args:
            self.calls.append (args)
            return ''
        answers = [('/jobs?', {'jobs': []}), ('/actions/runs/7/artifacts?', {'artifacts': [
                       {'name': name, 'expired': False} for name in beta.expected_files (DEVKITS)]}),
                   ('package_info.json?ref=' + 'a' * 40, {'version': '3.1.1'}),
                   ('devkits.json?ref=' + 'a' * 40, DEVKITS), ('/releases?', self.releases), ('/actions/runs/7', run ())]
        return json.dumps (next (answer for part, answer in answers if part in path))

    def test_publish (self):
        with mock.patch.object (beta, 'gh', self.gh), mock.patch ('builtins.print'), tempfile.TemporaryDirectory () as signed:
            beta.publish (REPO, 7, None, dry_run=True)
            with self.assertRaises (FileNotFoundError):  # never a Mac add-on that was not signed
                beta.publish (REPO, 7, signed, dry_run=False)
            self.assertEqual (self.calls, [])
            for version in (29, 30):
                pathlib.Path (signed, f'TapirAddOn_AC{version}_Mac.zip').write_text ('signed')
            beta.publish (REPO, 7, signed, dry_run=False)
        # The draft left behind goes, but it has no tag; the files are attached before it is published.
        self.assertEqual (self.calls[0], ('api', '-X', 'DELETE', f'repos/{REPO}/releases/99'))
        create, edit = self.calls[1:]
        self.assertEqual (create[:3], ('release', 'create', '3.1.1-beta.100'))
        files = [arg for arg in create if 'TapirAddOn_AC' in arg]
        self.assertEqual (len (files), 4)
        self.assertEqual ([file.startswith (signed) for file in files], [file.endswith ('_Mac.zip') for file in files])
        self.assertIn ('--draft', create)
        self.assertIn ('--prerelease', create)
        self.assertEqual (create[create.index ('--target') + 1], 'a' * 40)
        self.assertEqual (edit[:3], ('release', 'edit', '3.1.1-beta.100'))
        self.assertIn ('--draft=false', edit)
        self.assertIn ('--latest=false', edit)

    def test_the_dry_run_tells_the_workflow (self):
        arguments = ['beta_release.py', '--repo', REPO, '--run', '7', '--dry-run']
        with tempfile.TemporaryDirectory () as folder:
            output = pathlib.Path (folder, 'output')
            output.touch ()
            with mock.patch.object (beta, 'gh', self.gh), mock.patch ('builtins.print'), \
                    mock.patch.object (sys, 'argv', arguments), mock.patch.dict ('os.environ', GITHUB_OUTPUT=str (output)):
                beta.main ()
                self.assertEqual (output.read_text (), 'publish=true\n')
                output.write_text ('')
                self.releases.append (release ('3.1.1'))
                beta.main ()
                self.assertEqual (output.read_text (), '')

    def test_prune_keeps_the_newest_and_every_release (self):
        self.releases += [release ('2.0.0-beta.1'), release ('nightly', prerelease=True)]
        with mock.patch.object (beta, 'gh', self.gh), mock.patch ('builtins.print'):
            beta.prune (REPO, 1, dry_run=True)
            self.assertEqual (self.calls, [])
            beta.prune (REPO, 1, dry_run=False)
        self.assertEqual ([call[-1] for call in self.calls],
                          [f'repos/{REPO}/releases/97', f'repos/{REPO}/git/refs/tags/3.1.1-beta.97'])
        with self.assertRaises (ValueError):
            beta.delete (REPO, release ('3.1.0'))

    def test_notes (self):
        text = beta.notes (REPO, run (), '3.1.1', self.releases)
        self.assertIn ('`3.1.1 beta 100 (aaaaaaa)`', text)
        self.assertIn ('compare/' + 'b' * 40 + '...' + 'a' * 40, text)
        self.assertNotIn ('Changes since', beta.notes (REPO, run (), '3.1.1', [release ('3.1.0')]))


@unittest.skipUnless (shutil.which ('cmake'), 'no cmake')
class BuildHeaderTest (unittest.TestCase):
    """archicad-addon/Tools/WriteAddOnBuildCommit.cmake, whose header the About dialog shows."""

    def header (self, *defines):
        script = TOOLS.parent / 'archicad-addon' / 'Tools' / 'WriteAddOnBuildCommit.cmake'
        with tempfile.TemporaryDirectory () as folder:
            file = pathlib.Path (folder, 'AddOnBuildCommit.hpp')
            result = subprocess.run (['cmake', f'-DOUTPUT_FILE={file}', f'-DSOURCE_DIR={folder}', *defines, '-P', str (script)],
                                     capture_output=True)
            return file.read_text () if result.returncode == 0 else None

    def test_number (self):
        self.assertIn ('#define ADDON_BETA_BUILD "10962"\n', self.header ('-DBETA_BUILD=10962'))
        self.assertIn ('#define ADDON_BETA_BUILD ""\n', self.header ('-DBETA_BUILD='))
        self.assertIn ('#define ADDON_BETA_BUILD ""\n', self.header ())
        self.assertIsNone (self.header ('-DBETA_BUILD=1"x'))


class VersionResourceTest (unittest.TestCase):
    """The version a Windows add-on carries (archicad-addon/Tools/CompileResources.py), which the installer reads."""

    def resource (self, version):
        spec = importlib.util.spec_from_file_location ('CompileResources', TOOLS.parent / 'archicad-addon' / 'Tools' / 'CompileResources.py')
        module = importlib.util.module_from_spec (spec)
        with mock.patch.object (sys, 'path', [str (TOOLS.parent / 'archicad-addon' / 'Tools')] + sys.path):
            spec.loader.exec_module (module)
        with tempfile.TemporaryDirectory () as folder:
            path = pathlib.Path (folder)
            (path / 'AddOnVersion.hpp').write_text ('#define ADDON_VERSION "3.1.1"\n')
            compiler = object.__new__ (module.WinResourceCompiler)
            compiler.sourcesPath = compiler.resourceObjectsPath = path
            compiler.version = version
            compiler.WriteVersionResource ('TapirAddOn_AC29_Win')
            return (path / 'AddOnVersion.rc2').read_text ()

    def test_version (self):
        for version, expected in ((None, '3.1.1'), ('3.1.1', '3.1.1'), ('3.1.1-beta.10962', '3.1.1-beta.10962')):
            with self.subTest (version):
                text = self.resource (version)
                self.assertIn (f'VALUE "ProductVersion", "{expected}"', text)
                self.assertIn ('PRODUCTVERSION 3,1,1,0\n', text)
        with self.assertRaises (AssertionError):
            self.resource ('3.1.0-beta.1')


if __name__ == '__main__':
    unittest.main ()
