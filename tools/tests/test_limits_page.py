"""Tests of tools/generate_limits_page.py, which writes the rows of the API limits page
(docs/limits/index.html) and their translations (docs/assets/i18n/<lang>/limits.js) from
docs/limits/rows/, one file per row.

    python -m unittest discover tools/tests
"""

import pathlib
import sys
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import generate_limits_page as g  # noqa: E402

ALL = {lang: 'x' for lang in g.LANGS}


def row (**fields):
    base = {'want': dict (ALL, en='Do a thing'), 'status': 'Not possible', 'instead': dict (ALL, en='Do another'),
            'evidence': 'No function in <code>ACAPinc.h</code>.', 'issues': [12]}
    base.update (fields)
    return base


class GenerateLimitsPage (unittest.TestCase):
    def test_the_page_and_its_translations_are_up_to_date (self):
        stale = [p.relative_to (ROOT).as_posix () for p, text in g.outputs ().items ()
                 if p.read_text (encoding='utf-8') != text]
        self.assertEqual (stale, [], 'run python tools/generate_limits_page.py')

    def test_a_row_without_a_translation_is_refused (self):
        chrome = {lang: {} for lang in g.LANGS}
        want = dict (ALL, en='Do a thing')
        del want['ja']
        problems = g.problems_of ([('10-a', dict (ALL, en='A'), [('0010-x.json', row (want=want))])], chrome)
        self.assertEqual (problems, ['10-a/0010-x.json: "want" has no "ja"'])

    def test_a_text_the_hand_written_part_translates_needs_only_english (self):
        chrome = {lang: {'Nothing yet': 'y'} for lang in g.LANGS}
        areas = [('10-a', dict (ALL, en='A'), [('0010-x.json', row (instead={'en': 'Nothing yet'}))])]
        self.assertEqual (g.problems_of (areas, chrome), [])
        self.assertNotIn ("'Nothing yet'", g.js_rows_of (areas, 'de', chrome['de']))

    def test_rows_follow_their_file_names_and_texts_are_written_once (self):
        areas = [('10-a', dict (ALL, en='A'), [('0010-x.json', row (issues=[])),
                                                ('0020-y.json', row (want=dict (ALL, en='Second'), issues=[3, 4]))])]
        body = g.tbody_of (areas)
        self.assertLess (body.index ('Do a thing'), body.index ('Second'))
        self.assertIn ('>&ndash;</td>', body)
        self.assertIn ('issues/3">#3</a>, <a href="' + g.ISSUE_URL + '4">#4</a>', body)
        self.assertEqual (g.js_rows_of (areas, 'de', {}).count ("'Do another'"), 1)

    def test_keys_are_written_as_the_browser_reads_them (self):
        self.assertEqual (g.inner_html ('Archicad&rsquo;s <a href="../a/">Edit &gt; Undo</a> &amp; more'),
                          'Archicad’s <a href="../a/">Edit &gt; Undo</a> &amp; more')
        self.assertEqual (g.js_string ("it's"), "'it\\'s'")


if __name__ == '__main__':
    unittest.main ()
