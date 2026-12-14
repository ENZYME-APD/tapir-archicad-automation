"""Tests of tools/check_site_lists.py: what makes it fail, on small made-up pages."""

import pathlib
import sys
import unittest

sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parents[1]))

import check_site_lists as c


def row (name, group, placing, execute):
    codes = ', '.join (f'<code>{p}</code>' for p in placing)
    return (f'<tr><td class="cell-script" data-label="Tool"><div class="nm">'
            f'<a href="../grasshopper-components/#{name}">{name}</a></div></td>'
            f'<td data-label="Group">{group}</td><td data-label="Placed by">{codes}</td>'
            f'<td data-label="Execute writes" data-i18n>{execute}</td></tr>')


def page (*rows):
    return ('<section aria-labelledby="tool-components"><table class="schedule">'
            '<thead><tr><th>Tool</th><th>Group</th><th>Placed by</th><th>Execute writes</th></tr></thead>'
            '<tbody>' + ''.join (rows) + '</tbody></table></section>')


TOOLS = {
    'Walls': ('Design Tools', ['StartPoint', 'EndPoint'], True),
    'Lines': ('Document Tools', ['StartPoint', 'EndPoint'], False),
}
GOOD = [row ('Walls', 'Design Tools', ['StartPoint', 'EndPoint'], 'The settings'),
        row ('Lines', 'Document Tools', ['StartPoint', 'EndPoint'], 'Element ID, layer and draw order')]


class GuideTable (unittest.TestCase):

    def test_matching_table_passes (self):
        self.assertEqual (c.check_guide (TOOLS, page (*GOOD)), [])

    def test_missing_row_names_what_to_add (self):
        errors = c.check_guide (TOOLS, page (GOOD[0]))
        self.assertEqual (len (errors), 1)
        self.assertIn ('Lines has no row', errors[0])
        self.assertIn ('"Element ID, layer and draw order"', errors[0])

    def test_row_of_a_removed_component (self):
        errors = c.check_guide (TOOLS, page (*GOOD, row ('Stairs', 'Design Tools', [], 'The settings')))
        self.assertEqual (len (errors), 1)
        self.assertIn ('lists Stairs', errors[0])

    def test_wrong_group_inputs_and_execute (self):
        bad = row ('Walls', 'Document Tools', ['ReferenceLine'], 'Element ID, layer and draw order')
        errors = c.check_guide (TOOLS, page (bad, GOOD[1]))
        self.assertEqual (len (errors), 3, errors)

    def test_tool_that_gains_a_modify_command (self):
        tools = dict (TOOLS, Lines=('Document Tools', ['StartPoint', 'EndPoint'], True))
        errors = c.check_guide (tools, page (*GOOD))
        self.assertEqual (len (errors), 1)
        self.assertIn ('Execute of Lines writes "The settings"', errors[0])

    def test_duplicate_row (self):
        errors = c.check_guide (TOOLS, page (*GOOD, GOOD[0]))
        self.assertTrue (any ('two rows' in e for e in errors), errors)

    def test_missing_section (self):
        self.assertEqual (len (c.check_guide (TOOLS, '<section></section>')), 1)


class Links (unittest.TestCase):

    def test_links_to_missing_commands_and_components (self):
        pages = [('start/index.html', '<a href="../archicad-addon/#GetAddOnVersion">x</a>'
                                      '<a href="../archicad-addon/#GetOldThing">y</a>'
                                      '<a href="../grasshopper-components/#Walls">z</a>'
                                      '<a href="../grasshopper-components/#CreateDoors">w</a>')]
        errors = c.check_links (pages, {'GetAddOnVersion'}, {'Walls'})
        self.assertEqual (len (errors), 2, errors)
        self.assertIn ('command GetOldThing', errors[0])
        self.assertIn ('component CreateDoors', errors[1])

    def test_links_to_command_groups (self):
        pages = [('docs/index.html', '<a href="../archicad-addon/#group-element-commands">x</a>'
                                     '<a href="../archicad-addon/#group-mep-commands-extended">y</a>'
                                     '<a href="../archicad-addon/#group-old-commands">z</a>')]
        errors = c.check_links (pages, set (), set (), ['Element Commands', 'MEP Commands (extended)'])
        self.assertEqual (len (errors), 1, errors)
        self.assertIn ('command group group-old-commands', errors[0])

    def test_generated_files_are_skipped (self):
        names = [relative for relative, _ in c.hand_written_pages ()]
        self.assertNotIn ('archicad-addon/command_definitions.js', names)
        self.assertNotIn ('grasshopper-components/components.js', names)
        self.assertIn ('grasshopper/index.html', names)



class ProfilesTest (unittest.TestCase):

    def test_good_lines_pass (self):
        self.assertEqual (c.check_profiles ('{"profiles": {"jane-doe": ["Built the installer."]}}'), [])
        self.assertEqual (c.check_profiles ('{"about": "x", "profiles": {}}'), [])

    def test_what_the_page_would_not_show_fails (self):
        self.assertEqual (len (c.check_profiles ('{"profiles": {"jane": ["a", "b", "c", "d"]}}')), 1)
        self.assertEqual (len (c.check_profiles ('{"profiles": {"jane": ["' + 'x' * 201 + '"]}}')), 1)
        self.assertEqual (len (c.check_profiles ('{"profiles": {"jane": ["See https://example.com"]}}')), 1)
        self.assertEqual (len (c.check_profiles ('{"profiles": {"jane": ["<b>Me</b>"]}}')), 1)
        self.assertEqual (len (c.check_profiles ('{"profiles": {"-jane": ["Fine."]}}')), 1)
        self.assertEqual (len (c.check_profiles ('{"profiles": {"jane": "Fine."}}')), 1)
        self.assertEqual (len (c.check_profiles ('{"profiles": []}')), 1)
        self.assertEqual (len (c.check_profiles ('not json')), 1)

def site_page (body, prefix='../'):
    """A page with the shared header, breadcrumb and footer, each linking to every page, and body as its text."""
    every = ''.join (f'<li><a href="{prefix}{p}">{p}</a></li>' for p in ('', 'start/', 'hidden/', 'downloads/'))
    return (f'<header class="site-header"><nav class="site-nav"><ul>{every}</ul></nav></header>'
            f'<main id="main"><div class="page-head"><p class="crumb" data-i18n><a href="{prefix}">Tapir</a> / '
            f'<a href="{prefix}hidden/">Hidden</a></p></div><div class="wrap page-body">{body}</div></main>'
            f'<footer class="site-footer"><ul>{every}</ul></footer>')


class PageLinksTest (unittest.TestCase):

    def pages (self, **bodies):
        pages = {'': site_page ('<p><a href="start/">Get started</a> and <a href="downloads/">Downloads</a></p>', ''),
                 '404.html': site_page ('', ''),
                 'start/': site_page ('<p><a href="../start/">This page</a>, <a href="#install">install</a></p>'),
                 'hidden/': site_page (''),
                 'downloads/': site_page ('')}
        pages.update ({key.replace ('_', '/') + '/': body for key, body in bodies.items ()})
        return pages

    def test_page_only_the_header_footer_and_crumb_link_to_fails (self):
        errors = c.check_page_links (self.pages ())
        self.assertEqual (len (errors), 1, errors)
        self.assertIn ('docs/hidden/index.html', errors[0])

    def test_a_link_in_another_page_text_passes (self):
        for href in ('../hidden/', '../hidden/index.html', '/hidden/#part', 'https://archicad-api.com/hidden/'):
            with self.subTest (href=href):
                pages = self.pages (downloads=site_page (f'<p>See <a href="{href}">it</a>.</p>'))
                self.assertEqual (c.check_page_links (pages), [])

    def test_links_that_do_not_count (self):
        for href in ('../hidden/index.md', 'https://example.com/hidden/', '../assets/hidden/', '#hidden'):
            with self.subTest (href=href):
                pages = self.pages (downloads=site_page (f'<p>See <a href="{href}">it</a>.</p>'))
                self.assertEqual (len (c.check_page_links (pages)), 1)

    def test_a_link_to_itself_does_not_count (self):
        pages = self.pages (hidden=site_page ('<p><a href="../hidden/">Here</a></p>'))
        self.assertEqual (len (c.check_page_links (pages)), 1)

    def test_a_page_inside_the_shared_parts_is_left_out_to_their_end (self):
        # a link after the header's nested lists is the page's own again
        pages = self.pages (downloads=site_page ('') + '<p><a href="../hidden/">it</a></p>')
        self.assertEqual (c.check_page_links (pages), [])


if __name__ == '__main__':
    unittest.main ()


class RepositoryLinksTest (unittest.TestCase):

    BASE = 'https://github.com/ENZYME-APD/tapir-archicad-automation/'

    def setUp (self):
        import tempfile
        self.folder = tempfile.TemporaryDirectory ()
        self.root = pathlib.Path (self.folder.name)
        (self.root / 'src').mkdir ()
        (self.root / 'src' / 'Main.cpp').write_text ('int a;\nvoid Initialize (void)\n{\n}\n', encoding='utf-8')

    def tearDown (self):
        self.folder.cleanup ()

    def check (self, text):
        return c.check_repository_links ([('page/index.html', text)], self.root)

    def test_links_to_paths_that_exist_pass (self):
        self.assertEqual (self.check (f'<a href="{self.BASE}blob/main/src/Main.cpp#L2">x</a> '
                                      f'<a href="{self.BASE}tree/main/src/">src</a>'), [])

    def test_a_link_to_a_missing_path_fails (self):
        errors = self.check (f'<a href="{self.BASE}blob/main/src/Gone.cpp">x</a>')
        self.assertEqual (len (errors), 1)
        self.assertIn ('src/Gone.cpp', errors[0])

    def test_code_at_a_line_that_is_still_there_passes (self):
        self.assertEqual (self.check ('<button data-code-file="src/Main.cpp" data-code-at="void Initialize (void)">'), [])
        self.assertEqual (self.check ('<button data-code-file="src/Main.cpp" data-code-lines="4">'), [])

    def test_code_of_a_missing_file_or_line_fails (self):
        self.assertIn ('src/Old.cpp', self.check ('<button data-code-file="src/Old.cpp">')[0])
        errors = self.check ('<button data-code-at="void Start ()" data-code-file="src/Main.cpp">')
        self.assertEqual (len (errors), 1)
        self.assertIn ('void Start ()', errors[0])

    def test_the_line_is_read_unescaped (self):
        (self.root / 'src' / 'a.cs').write_text ('Task<int> Run()', encoding='utf-8')
        self.assertEqual (self.check ('<button data-code-file="src/a.cs" data-code-at="Task&lt;int&gt; Run()">'), [])


class MarkdownLinksTest (unittest.TestCase):

    HEAD = ('<head><link rel="canonical" href="https://archicad-api.com/{0}">'
            '<link rel="alternate" type="text/markdown" href="index.md" title="This page as Markdown">'
            '<link rel="alternate" type="text/plain" href="{1}llms.txt" title="llms.txt"></head><body></body>')

    def test_pages_with_both_links_pass (self):
        pages = {'': self.HEAD.format ('', ''), 'mcp/': self.HEAD.format ('mcp/', '../'),
                 'tutorials/first-python-script/': self.HEAD.format ('tutorials/first-python-script/', '../../')}
        self.assertEqual (c.check_markdown_links (pages, list (pages)), [])

    def test_a_page_without_its_links_fails_and_names_them (self):
        errors = c.check_markdown_links ({'mcp/': '<head></head>'}, ['mcp/'])
        self.assertEqual (len (errors), 1)
        self.assertIn ('docs/mcp/index.html', errors[0])
        self.assertIn ('href="index.md"', errors[0])
        self.assertIn ('href="../llms.txt"', errors[0])

    def test_a_wrong_depth_to_llms_txt_fails (self):
        pages = {'tutorials/first-python-script/': self.HEAD.format ('tutorials/first-python-script/', '../')}
        errors = c.check_markdown_links (pages, list (pages))
        self.assertEqual (len (errors), 1)
        self.assertIn ('href="../../llms.txt"', errors[0])

    def test_links_in_the_body_do_not_count (self):
        text = '<head></head><body>' + self.HEAD.format ('mcp/', '../') + '</body>'
        self.assertEqual (len (c.check_markdown_links ({'mcp/': text}, ['mcp/'])), 1)

    def test_pages_without_a_copy_are_left_alone (self):
        self.assertEqual (c.check_markdown_links ({'pager/': '<head></head>'}, ['mcp/']), [])
