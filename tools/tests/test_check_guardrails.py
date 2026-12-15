"""Tests of tools/check_guardrails.py: what makes it fail, on the small checks in guardrails/."""

import contextlib
import io
import json
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parents[1]))

import check_guardrails as g

HERE = pathlib.Path (__file__).resolve ().parent / 'guardrails'


def spec (name):
    return json.loads ((HERE / name).read_text (encoding='utf-8'))


def findings (name):
    return g.compare (name, spec ('base.json'), spec (name))


class CompareTest (unittest.TestCase):
    def test_unchanged_passes (self):
        self.assertEqual (findings ('base.json'), [])
        self.assertEqual (g.changed_expectations ('base.json', spec ('base.json'), spec ('base.json')), [])

    def test_fewer_rows (self):
        found = findings ('fewer_rows.json')
        self.assertEqual (len (found), 1)
        self.assertIn ('5 assertion row(s), the base has 6', found[0])
        self.assertIn ('steps "read the wall back" expect[3] (detailsOfElements[0].layer)', found[0])

    def test_expect_any_counts_its_rows_and_is_a_gate (self):
        found = findings ('expect_any.json')
        # its two case rows replace the one row: no fewer rows, but a new expectAny
        self.assertFalse (any ('assertion row' in f for f in found), found)
        self.assertTrue (any ('expectAny[0]: new or changed expectAny ("the layer, or the Archicad Layer")' in f for f in found), found)
        self.assertEqual (len (g.assertions (spec ('expect_any.json'))), 7)

    def test_version_gate (self):
        found = findings ('version_gate.json')
        self.assertTrue (any ('steps "read the wall back" expect[2]' in f and '${acVersion}' in f for f in found), found)

    def test_version_gate_by_another_name (self):
        head = spec ('version_gate.json')
        head['steps'][0]['save'] = {'v': 'version'}
        head['steps'][2]['expect'][2]['expr'] = '${v} - 28.5'
        self.assertTrue (any ('${v}' in f for f in g.compare ('x.json', spec ('base.json'), head)))

    def test_existing_gate_is_not_reported_again (self):
        base = spec ('version_gate.json')
        self.assertEqual (g.compare ('x.json', base, spec ('version_gate.json')), [])

    def test_language_gate (self):
        self.assertEqual (findings ('language_gate.json'), ['language_gate.json: skipInLanguage GER: new language gate'])

    def test_raised_min_archicad_and_skip (self):
        head = spec ('base.json')
        head['minArchicad'] = '29'
        head['skip'] = {'issue': 1, 'why': 'fails'}
        found = g.compare ('x.json', spec ('base.json'), head)
        self.assertIn ('x.json: minArchicad 27 -> 29: a version gate', found)
        self.assertIn ('x.json: skip: the check is taken out', found)

    def test_wider_tolerance (self):
        found = findings ('wider_tol.json')
        self.assertEqual (len (found), 2, found)
        self.assertIn ('begCoordinate.x): tol 0.001 -> 0.5', found[0])
        self.assertIn ('height): eq 3 -> approx with tol 0.1', found[1])

    def test_narrower_tolerance_passes (self):
        head = spec ('base.json')
        head['steps'][2]['expect'][0]['tol'] = 1e-9
        self.assertEqual (g.compare ('x.json', spec ('base.json'), head), [])

    def test_removed_step (self):
        self.assertIn ('removed_step.json: steps "create a wall": step removed', findings ('removed_step.json'))

    def test_renamed_step_with_more_rows_passes (self):
        self.assertEqual (findings ('renamed_step.json'), [])
        self.assertEqual (g.changed_expectations ('r.json', spec ('base.json'), spec ('renamed_step.json')), [])

    def test_changed_value_is_no_weakening_but_a_change (self):
        self.assertEqual (findings ('changed_value.json'), [])
        changed = g.changed_expectations ('c.json', spec ('base.json'), spec ('changed_value.json'))
        self.assertEqual (changed, ['c.json: steps "read the wall back" expect[3] (detailsOfElements[0].layer): changed or removed'])

    def test_deleted_file (self):
        self.assertEqual (g.compare ('d.json', spec ('base.json'), None), ['d.json: deleted, with its 6 assertion row(s)'])

    def test_cli_compare (self):
        base, head = str (HERE / 'base.json'), str (HERE / 'changed_value.json')
        with contextlib.redirect_stdout (io.StringIO ()):
            self.cli (base, head)

    def cli (self, base, head):
        self.assertEqual (g.main (['--compare', base, head]), 0)
        self.assertEqual (g.main (['--compare', base, head, '--any-change']), 1)
        self.assertEqual (g.main (['--compare', base, str (HERE / 'fewer_rows.json'), '--approved']), 0)
        self.assertEqual (g.main (['--compare', str (HERE / 'none.json'), head, '--any-change']), 0)


LEANS = {
    'title': 'A check that leans on the template',
    'steps': [
        {'id': 'surfaces', 'command': 'GetAttributesByType', 'creates': False, 'params': {'attributeType': 'Surface'},
         'save': {'s2': 'attributes[1].attributeId.guid', 's1': 'attributes[0].attributeId.guid'}},
        {'id': 'map', 'command': 'GetNavigatorItemTree', 'creates': False, 'params': {'navigatorMapId': 'ProjectMap'},
         'expect': [{'path': 'navigatorItemTree.children[0].navigatorItem.children[0].navigatorItem.type', 'eq': 'StoryItem'}]},
        {'id': 'sections', 'command': 'GetDatabases', 'creates': False, 'params': {'types': ['Section']},
         'expect': [{'path': 'databases', 'len': 1}]},
        {'id': 'parent', 'command': 'CreateLibraryParts', 'params': {'libraryParts': [{'parentName': 'General GDL Object'}]}},
        {'id': 'mine', 'command': 'GetAttributesByType', 'creates': False,
         'params': {'attributeType': 'Surface', 'attributeIds': [{'guid': '${made}'}]},
         'save': {'x': 'attributes[1].attributeId.guid'}},
        {'id': 'walls', 'command': 'GetElementsByType', 'creates': False, 'params': {'elementType': 'Wall'},
         'expect': [{'path': 'elements', 'len': 1}]},
        {'id': 'an object of the library', 'command': 'GetAvailableLibraryParts', 'creates': False,
         'params': {'filterByTypeId': 'Object'}, 'save': {'objectParent': 'libraryParts[0].guid'}},
    ]}


class TemplateTest (unittest.TestCase):
    """(f): a check that leans on the international template fails in another language's Archicad (#4003)."""

    def test_a_count_relative_to_a_saved_list_is_not_the_templates (self):
        def check (length):
            return {'steps': [{'id': 'before', 'command': 'GetDatabases', 'creates': False, 'params': {'types': ['Section']},
                               'save': {'before': 'databases[*].databaseId.guid'}},
                              {'id': 'after', 'command': 'GetDatabases', 'creates': False, 'params': {'types': ['Section']},
                               'expect': [{'path': 'databases', 'len': length}]}]}
        self.assertEqual (g.template_findings ('x.json', None, check ('count(${before}) + 1')), [])
        for fixed in (1, '1 + 0', 'count + 1'):
            self.assertEqual (len (g.template_findings ('x.json', None, check (fixed))), 1, fixed)

    def test_what_leans_on_the_template (self):
        found = g.template_findings ('t.json', None, LEANS)
        self.assertEqual (len (found), 4)
        self.assertIn ('steps "an object of the library" save objectParent (libraryParts[0].guid)', found[3])
        self.assertIn ('steps "surfaces" save s2 (attributes[1].attributeId.guid): picks the template\'s item', found[0])
        self.assertIn ('steps "sections" expect[0] (databases): counts what the template has', found[1])
        self.assertIn ('steps "parent": "General GDL Object"', found[2])
        # the first item, items the check named or made, elements of an empty project, and the Project Map's
        # own levels (project, stories group, story: Archicad's, the same in every language) are not the template's
        self.assertFalse (any ('s1' in f or '"mine"' in f or '"walls"' in f or '"map"' in f for f in found))

    def test_only_new_or_changed_steps (self):
        self.assertEqual (g.template_findings ('t.json', LEANS, LEANS), [])
        changed = json.loads (json.dumps (LEANS))
        changed['steps'][2]['expect'].append ({'path': 'databases[0].name', 'exists': True})
        found = g.template_findings ('t.json', LEANS, changed)
        self.assertEqual (len (found), 1)
        self.assertIn ('steps "sections"', found[0])

    def test_compare_reports_it_too (self):
        base = {'title': 't', 'steps': LEANS['steps'][4:]}
        head = {'title': 't', 'steps': LEANS['steps'][4:] + [LEANS['steps'][0]]}
        self.assertEqual (len ([f for f in g.compare ('t.json', base, head) + g.template_findings ('t.json', base, head)
                                if 'template' in f]), 1)


@unittest.skipUnless (shutil.which ('git'), 'needs git')
class RefsTest (unittest.TestCase):
    """check_refs on a throwaway repository: a new check is not compared, a weakened one is, and a
    generated doc fails."""

    def setUp (self):
        self.dir = tempfile.mkdtemp ()
        self.cwd = os.getcwd ()
        os.chdir (self.dir)
        for args in (['init', '-q', '-b', 'main'], ['config', 'user.email', 't@t'], ['config', 'user.name', 't'],
                     ['config', 'commit.gpgsign', 'false'], ['config', 'core.autocrlf', 'false']):
            subprocess.run (['git', *args], check=True)
        os.makedirs ('archicad-addon/Test/checks')
        shutil.copy (HERE / 'base.json', 'archicad-addon/Test/checks/wall.json')
        self.commit ('base')
        subprocess.run (['git', 'checkout', '-q', '-b', 'change'], check=True)

    def tearDown (self):
        os.chdir (self.cwd)
        shutil.rmtree (self.dir, ignore_errors=True)

    def commit (self, message):
        subprocess.run (['git', 'add', '-A'], check=True)
        subprocess.run (['git', 'commit', '-q', '-m', message], check=True)

    def test_new_check_and_weakened_check (self):
        shutil.copy (HERE / 'fewer_rows.json', 'archicad-addon/Test/checks/new.json')
        self.commit ('a new check')
        self.assertEqual (g.check_refs ('main', 'HEAD'), [])
        shutil.copy (HERE / 'fewer_rows.json', 'archicad-addon/Test/checks/wall.json')
        self.commit ('weaken')
        found = g.check_refs ('main', 'HEAD')
        self.assertEqual (len (found), 1)
        self.assertTrue (found[0].startswith ('archicad-addon/Test/checks/wall.json: 5 assertion row(s)'))

    def test_a_new_check_that_leans_on_the_template (self):
        pathlib.Path ('archicad-addon/Test/checks/leans.json').write_text (json.dumps (LEANS))
        self.commit ('a new check that leans on the template')
        found = g.check_refs ('main', 'HEAD')
        self.assertEqual (len (found), 4)
        self.assertTrue (all (f.startswith ('archicad-addon/Test/checks/leans.json: ') for f in found))

    def test_generated_docs (self):
        os.makedirs ('docs/commands')
        pathlib.Path ('docs/commands/walls.md').write_text ('x')
        pathlib.Path ('docs/llms.txt').write_text ('x')
        self.commit ('docs')
        self.assertEqual (g.check_refs ('main', 'HEAD'),
                          ['docs/commands/walls.md: generated by the weekly release; change its generator or source instead'])


if __name__ == '__main__':
    unittest.main ()
