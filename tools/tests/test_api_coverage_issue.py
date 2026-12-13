"""The issues api_coverage_issues.yml opens for the Archicad API items Tapir does not use yet."""

import json
import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname (os.path.abspath (__file__))
sys.path.insert (0, os.path.dirname (HERE))
import api_coverage_issue as issue  # noqa: E402

SCRIPT = os.path.join (os.path.dirname (HERE), 'api_coverage_issue.py')


def Item (itemId, header, status='open', versions=(29, 30)):
    return {'id': itemId, 'kind': 'C function', 'group': 'Element', 'brief': 'Does | a thing.',
            'declaration': f'GSErrCode {itemId} (void)', 'header': header, 'versions': list (versions),
            'olderNames': [], 'status': status, 'reason': '', 'pullRequests': [], 'issues': []}


def Coverage (*items):
    return {'items': list (items)}


def Ids (body):
    return issue.MARKER.search (body).group (1).split ()


class NextTest (unittest.TestCase):
    def test_only_open_items_are_handed_out(self):
        body = issue.Next (Coverage (Item ('A', 'a.h'), Item ('B', 'a.h', 'done'), Item ('C', 'a.h', 'claimed'),
                                     Item ('D', 'a.h', 'in progress'), Item ('E', 'a.h', 'not applicable')), [], 8)
        self.assertEqual (Ids (body), ['A'])
        self.assertIn ('lists 1 Archicad API items as open', body)
        self.assertIn ('All in one pull request', body)

    def test_nothing_open_writes_nothing(self):
        self.assertEqual (issue.Next (Coverage (Item ('A', 'a.h', 'done')), [], 8), '')

    def test_items_a_closed_issue_left_or_an_open_issue_names_are_skipped(self):
        coverage = Coverage (Item ('A', 'a.h'), Item ('B', 'a.h'), Item ('C', 'b.h'))
        closed = ['<!-- api-coverage: A B -->\n<!-- api-coverage-left: A -->']
        self.assertEqual (Ids (issue.Next (coverage, closed, 8, ['<!-- api-coverage: C -->'])), ['B'])

    def test_the_header_with_the_most_items_comes_first_and_small_headers_share_a_part(self):
        coverage = Coverage (Item ('S1', 'small.h'), *[Item (f'L{k}', 'large.h') for k in range (3)], Item ('T1', 'tiny.h'))
        body = issue.Next (coverage, [], 8)
        self.assertEqual (Ids (body), ['L0', 'L1', 'L2', 'S1', 'T1'])
        self.assertNotIn ('| 2 |', body)

    def test_a_large_new_devkit_is_split_into_at_most_six_parts_by_header(self):
        items = [Item (f'M{k:03}', 'Modules/MEPAPI/Pipe.hpp') for k in range (20)] + \
                [Item (f'N{k:03}', 'Modules/MEPAPI/Duct.hpp') for k in range (12)] + \
                [Item (f'P{k:03}', 'Modules/MEPAPI/Port.hpp') for k in range (40)]
        body = issue.Next (Coverage (*items), [], 8)
        # Port.hpp needs five parts; Pipe.hpp's three or Duct.hpp's two more would make more than six,
        # so they wait for the next issue: whole headers only.
        self.assertEqual (Ids (body), [f'P{k:03}' for k in range (40)])
        parts = {line.split (' | ')[0] for line in body.splitlines () if line.startswith ('| ') and '`' in line}
        self.assertEqual (len (parts), 5)
        self.assertIn ('lists 72 Archicad API items as open: no Tapir command calls them yet; this issue takes 40', body)
        self.assertIn ('into exactly the 5 parts', body)

    def test_whole_headers_fill_up_to_six_parts(self):
        items = [Item (f'P{k:03}', 'Port.hpp') for k in range (40)] + [Item (f'D{k:03}', 'Duct.hpp') for k in range (8)]
        self.assertEqual (len (Ids (issue.Next (Coverage (*items), [], 8))), 48)

    def test_a_header_too_large_for_one_issue_gives_its_first_items(self):
        items = [Item (f'X{k:03}', 'x.hpp') for k in range (100)]
        self.assertEqual (Ids (issue.Next (Coverage (*items), [], 8)), [f'X{k:03}' for k in range (48)])

    def test_a_table_cell_never_breaks_the_table(self):
        body = issue.Next (Coverage (Item ('A', 'a.h', versions=(25, 26, 27))), [], 8)
        self.assertIn ('| 1 | `A` | 25–27 | Does \\| a thing. |', body)


class LeftTest (unittest.TestCase):
    def test_items_used_on_main_ruled_out_or_gone_are_not_left(self):
        coverage = Coverage (Item ('A', 'a.h', 'claimed'), Item ('B', 'a.h', 'done'), Item ('C', 'a.h', 'merged'),
                             Item ('D', 'a.h', 'in progress'), Item ('E', 'a.h', 'skipped'), Item ('F', 'a.h'))
        # D: an open pull request calls it, so the issue waits for that pull request to merge.
        self.assertEqual (issue.Left (coverage, '<!-- api-coverage: A B C D E F G -->'), ['A', 'D', 'F'])

    def test_a_body_without_the_list_is_not_ours(self):
        self.assertEqual (issue.Left (Coverage (), 'Please add ACAPI_Foo'), ['?'])


class CommandLineTest (unittest.TestCase):
    def test_next_and_left(self):
        with tempfile.TemporaryDirectory () as folder:
            def Write (name, data):
                path = os.path.join (folder, name)
                with open (path, 'w', encoding='utf-8') as f:
                    f.write (data if isinstance (data, str) else json.dumps (data))
                return path
            coverage = Write ('coverage.json', Coverage (Item ('ACAPI::Favorite::FavoriteFolder::GetPath', 'f.hpp')))
            body = subprocess.run ([sys.executable, '-I', SCRIPT, 'next', coverage, Write ('c.json', []),
                                    Write ('o.json', []), 'x'], capture_output=True, text=True, check=True).stdout
            self.assertEqual (Ids (body), ['ACAPI::Favorite::FavoriteFolder::GetPath'])
            left = subprocess.run ([sys.executable, '-I', SCRIPT, 'left', coverage, Write ('body.md', body)],
                                   capture_output=True, text=True, check=True).stdout
            self.assertEqual (left.strip (), 'ACAPI::Favorite::FavoriteFolder::GetPath')


if __name__ == '__main__':
    unittest.main ()
