"""Tests of tools/generate_script_list.py, which writes the plain index of every marketplace script
into the Scripts page (docs/scripts/index.html).

    python -m unittest discover tools/tests
"""

import pathlib
import sys
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import generate_script_list as g  # noqa: E402

PAGE = '''<ul id="script-categories" hidden>
                <li data-value="quality-assurance" data-i18n data-code="QA">Quality assurance</li>
                <li data-value="import-export" data-i18n data-code="IE">Import and export</li>
                <li data-value="utilities" data-i18n data-code="UT">Utilities</li>
            </ul>
            <section id="script-index" aria-labelledby="script-index-title">
                <p>old</p>
            </section>
            <!-- /script-index -->
'''


def listing (slug, name, category, summary='Does a thing.'):
    return {'slug': slug, 'name': name, 'category': category, 'summary': summary}


class Index (unittest.TestCase):

    def test_groups_follow_the_page_order_and_names_are_sorted (self):
        result = g.build (PAGE, [listing ('b', 'Zeta', 'import-export'), listing ('a', 'Alpha', 'import-export'),
                                 listing ('c', 'Check & fix <it>', 'quality-assurance', 'Finds "this".')])
        self.assertNotIn ('<p>old</p>', result)
        self.assertLess (result.index ('>Quality assurance</h3>'), result.index ('>Import and export</h3>'))
        self.assertNotIn ('>Utilities</h3>', result)                     # a category without scripts
        self.assertLess (result.index ('?s=a"'), result.index ('?s=b"'))
        self.assertIn ('<a href="?s=c">Check &amp; fix &lt;it&gt;</a> <span>Finds "this".</span>', result)
        self.assertEqual (g.build (result, [listing ('b', 'Zeta', 'import-export'), listing ('a', 'Alpha', 'import-export'),
                                            listing ('c', 'Check & fix <it>', 'quality-assurance', 'Finds "this".')]), result)

    def test_a_category_the_page_does_not_list_stops_it (self):
        with self.assertRaises (SystemExit):
            g.build (PAGE, [listing ('a', 'A', 'no-such-category')])

    def test_the_page_has_its_index_and_every_category_of_the_scripts (self):
        # The index may lag behind a merged script until the weekly release writes it again;
        # what must hold is that it can be written.
        text = g.PAGE.read_text (encoding='utf-8')
        listings = g.accepted_listings (ROOT)
        self.assertTrue (listings)
        self.assertIn ('<a href="?s=', g.build (text, listings))


if __name__ == '__main__':
    unittest.main ()
