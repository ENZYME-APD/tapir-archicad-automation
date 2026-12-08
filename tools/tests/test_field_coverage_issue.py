"""Tests of tools/field_coverage_issue.py: which fields the next issue takes, and which are left."""

import os
import re
import sys
import unittest

sys.path.insert (0, os.path.join (os.path.dirname (__file__), '..'))

import field_coverage_issue as fci  # noqa: E402


def Field (path, status='generic only', measured=None):
    field = {'path': path, 'kind': 'Real', 'readOnly': False, 'variant': None, 'status': status}
    if measured:
        field['measured'] = {'generic': measured}
    return field


def Coverage (*types):
    return {'types': [{'struct': struct, 'members': [struct], 'fields': fields} for struct, fields in types]}


class TestChoose (unittest.TestCase):

    def test_the_type_with_most_open_fields_goes_first_and_written_fields_are_left_out (self):
        coverage = Coverage (
            ('API_SmallType', [Field ('a'), Field ('b', status='key, written')]),
            ('API_BigType', [Field ('x'), Field ('y'), Field ('z', status='read only')]))
        chosen = fci.Choose (coverage, set (), 15)
        self.assertEqual ([(t['struct'], [f['path'] for f in fields]) for t, fields in chosen],
                          [('API_BigType', ['x', 'y']), ('API_SmallType', ['a'])])

    def test_whole_types_up_to_six_parts (self):
        coverage = Coverage (
            ('API_A', [Field (f'a{i}') for i in range (8)]),
            ('API_B', [Field (f'b{i}') for i in range (5)]),
            ('API_C', [Field (f'c{i}') for i in range (3)]))
        # A cap of 6 x 2 = 12: A (8) fits, B (5) would not, C (3) still does.
        chosen = fci.Choose (coverage, set (), 2)
        self.assertEqual ([t['struct'] for t, _ in chosen], ['API_A', 'API_C'])

    def test_a_type_larger_than_the_cap_gives_its_first_fields (self):
        coverage = Coverage (('API_Huge', [Field (f'f{i}') for i in range (20)]), ('API_Small', [Field ('s')]))
        chosen = fci.Choose (coverage, set (), 2)
        self.assertEqual (len (chosen), 1)
        self.assertEqual ([f['path'] for f in chosen[0][1]], [f'f{i}' for i in range (12)])

    def test_refused_and_earlier_left_fields_are_skipped (self):
        coverage = Coverage (('API_T', [Field ('kept', measured='applied'), Field ('refused', measured='refused'),
                                        Field ('left')]))
        chosen = fci.Choose (coverage, {'API_T:left'}, 15)
        self.assertEqual ([f['path'] for f in chosen[0][1]], ['kept'])


class TestBodyAndLeft (unittest.TestCase):

    def test_the_body_names_its_fields_and_left_reads_them_back (self):
        coverage = Coverage (('API_T', [Field ('one', measured='applied'), Field ('two')]))
        body = fci.Next (coverage, [], 15)
        self.assertTrue (body.startswith ('<!-- field-coverage: API_T:one API_T:two -->'))
        self.assertIn ('kept by SetElementFields', body)
        self.assertIn ('All in one pull request', body)
        self.assertEqual (fci.Left (coverage, body), ['API_T:one', 'API_T:two'])
        coverage['types'][0]['fields'][0]['status'] = 'key, written'
        self.assertEqual (fci.Left (coverage, body), ['API_T:two'])

    def test_a_large_type_gets_parts_of_about_equal_size (self):
        coverage = Coverage (('API_T', [Field (f'f{i}') for i in range (5)]))
        body = fci.Next (coverage, [], 2)
        self.assertIn ('exactly the 3 parts of the Part column, split by element type', body)
        self.assertEqual ([line.split (' | ')[0] for line in body.splitlines () if line.startswith ('| ') and '`API_T`' in line],
                          ['| 1', '| 1', '| 2', '| 2', '| 3'])

    def test_each_part_is_one_element_type (self):
        coverage = Coverage (('API_A', [Field ('a1'), Field ('a2'), Field ('a3')]), ('API_B', [Field ('b1')]),
                             ('API_C', [Field ('c1')]))
        chosen = fci.Choose (coverage, set (), 15)
        self.assertEqual ([(t['struct'], [f['path'] for f in fields]) for t, fields in fci.Parts (chosen, 15)],
                          [('API_A', ['a1', 'a2', 'a3']), ('API_B', ['b1']), ('API_C', ['c1'])])
        body = fci.Next (coverage, [], 15)
        self.assertIn ('| 2 | `API_B` | `b1` |', body)
        self.assertIn ('exactly the 3 parts', body)

    def test_at_most_six_parts_however_small_the_types (self):
        coverage = Coverage (*[(f'API_T{i}', [Field ('x')]) for i in range (8)])
        self.assertEqual (len (fci.Choose (coverage, set (), 15)), 6)

    def test_a_body_without_the_list_is_not_judged (self):
        self.assertEqual (fci.Left (Coverage (), 'written by a person'), ['?'])

    def test_fields_an_earlier_issue_left_are_not_handed_out_again (self):
        coverage = Coverage (('API_T', [Field ('a'), Field ('b')]))
        closed = ['...\n<!-- field-coverage-left: API_T:a API_T:b -->\n']
        self.assertEqual (fci.Next (coverage, closed, 15), '')

    def test_the_types_of_open_issues_are_left_to_them (self):
        coverage = Coverage (('API_Big', [Field ('a'), Field ('b')]), ('API_Small', [Field ('s')]))
        first = fci.Next (coverage, [], 15)
        self.assertIn ('API_Big:a', first)
        # API_Small fits in the first issue too; with only API_Big open, the next takes API_Small.
        coverage2 = Coverage (('API_Big', [Field (f'b{i}') for i in range (20)]), ('API_Small', [Field ('s')]))
        openBody = fci.Next (coverage2, [], 2)
        self.assertNotIn ('API_Small', openBody)
        second = fci.Next (coverage2, [], 2, [openBody])
        self.assertTrue (second.startswith ('<!-- field-coverage: API_Small:s -->'))
        self.assertEqual (fci.Next (coverage2, [], 2, [openBody, second]), '')

    def test_a_family_of_an_open_issue_is_left_to_it (self):
        coverage = Coverage (('API_RailingType', [Field ('defNode.a'), Field ('defNode.b')]),
                             ('API_RailingNodeType', [Field ('a')]), ('API_WallType', [Field ('w')]))
        openBody = fci.Next (coverage, [], 15)
        self.assertIn ('API_RailingNodeType:a', openBody)
        coverage = Coverage (('API_RailingType', [Field (f'f{i}') for i in range (20)]),
                             ('API_RailingNodeType', [Field ('a')]), ('API_WallType', [Field ('w')]))
        openBody = fci.Next (coverage, [], 2)
        self.assertEqual (openBody.count ('API_RailingType:'), 12)
        self.assertTrue (fci.Next (coverage, [], 2, [openBody]).startswith ('<!-- field-coverage: API_WallType:w -->'))
        self.assertEqual (fci.Family ('API_CWFrameType'), fci.Family ('API_CurtainWallType'))
        self.assertEqual (fci.Family ('API_LineType'), 'API_LineType')

    def test_nothing_left_gives_no_body (self):
        self.assertEqual (fci.Next (Coverage (('API_T', [Field ('a', status='key, read')])), [], 15), '')



class TestWorkflowReadsTheBody (unittest.TestCase):
    """.github/workflows/field_coverage_issues.yml counts an issue's fields and names its types from the
    body's table rows with a grep pattern of its own: when the table changes and the pattern no longer
    matches, the step stops and no issue opens (#3705 added the Part column before the type)."""

    def test_the_workflow_pattern_finds_every_row_and_type (self):
        workflow = os.path.join (os.path.dirname (__file__), '..', '..', '.github', 'workflows', 'field_coverage_issues.yml')
        with open (workflow, encoding='utf-8') as file:
            found = re.search (r"rows=\$\(grep -E '([^']+)' body\.md", file.read ())
        self.assertIsNotNone (found, 'the workflow no longer reads the rows with rows=$(grep -E \'...\' body.md)')
        coverage = Coverage (('API_WallType', [Field (f'w{i}') for i in range (3)]), ('API_SlabType', [Field ('s1')]))
        body = fci.Next (coverage, [], 2)
        rows = [line for line in body.splitlines () if re.search (found.group (1), line)]
        self.assertEqual (len (rows), 4)
        types = []
        for row in rows:
            name = re.search (r'`API_([A-Za-z0-9]+)Type`', row).group (1)
            if not types or types[-1] != name:
                types.append (name)
        self.assertEqual (types, ['Wall', 'Slab'])

if __name__ == '__main__':
    unittest.main ()
