"""Tests of tools/generate_language_pages.py, which writes the copies of the site's pages in each
language (docs/<code>/<page>/index.html) from the dictionaries site.js uses in the browser.

    python -m unittest discover tools/tests
"""

import pathlib
import re
import sys
import tempfile
import unittest
import urllib.parse

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import generate_language_pages as g  # noqa: E402

SITE = 'https://archicad-api.com/'

PAGE = '''<!DOCTYPE html>
<html lang="en" data-copy="Copy" data-copied="Copied" data-i18n-pages="start">
<head>
<title data-i18n>Get started | Tapir</title>
<meta name="description" data-i18n-attrs="content" content="Install Tapir &amp; run a script.">
<link rel="canonical" href="https://archicad-api.com/start/">
<script type="application/ld+json">
{ "@type": "BreadcrumbList", "itemListElement": [
    { "@type": "ListItem", "position": 1, "name": "Tapir", "item": "https://archicad-api.com/" },
    { "@type": "ListItem", "position": 2, "name": "Get started", "item": "https://archicad-api.com/start/" } ] }
</script>
<meta property="og:title" content="Get started | Tapir">
<meta property="og:description" content="Install Tapir &amp; run a script.">
<meta property="og:url" content="https://archicad-api.com/start/">
<link rel="stylesheet" href="../assets/site.css">
<script>try { var l = /[?&]lang=([A-Za-z]{2})(?:[&#]|$)/.exec (location.search); } catch (e) {}</script>
<script src="../assets/site.js" defer></script>
</head>
<body>
<header class="site-header"><nav class="site-nav" aria-label="Site"><a href="../scripts/">Scripts</a> <a href="../tutorials/first-python-script/">Tutorial</a></nav></header>
<main>
<h1 data-i18n>Get <em>started.</em></h1>
<p data-i18n>Read the <a href="../docs/#intro">docs</a> &rarr; then run it.</p>
<p data-i18n>No translation here.</p>
<img src="shot.png" alt="A wall" data-i18n-attrs="alt">
<template><p data-i18n>Get <em>started.</em></p></template>
</main>
</body>
</html>
'''

DICTIONARY = {
    'Get started | Tapir': 'Loslegen | Tapir',
    'Install Tapir & run a script.': 'Tapir installieren & ein Skript ausführen.',
    'Scripts': 'Skripte',
    'Site': 'Website',
    'Get started': 'Loslegen',
    'Get <em>started.</em>': 'Jetzt <em>loslegen.</em>',
    'Read the <a href="../docs/#intro">docs</a> → then run it.': 'Die <a href="../docs/#intro">Doku</a> lesen → dann ausführen.',
    'A wall': 'Eine Wand',
}


def fake_page (path, source):
    page = g.Page.__new__ (g.Page)
    page.path, page.source, page.file = path, source, None
    page.dictionaries, page.partial = ['start'], False
    return page


def copy_of (source, pages=('', 'start/', 'scripts/', 'docs/')):
    languages, shared_text, shared_attrs = g.read_site_js ()
    translator = g.Translator ('de', 'de', {g.collapse (k): v for k, v in DICTIONARY.items ()}, shared_text, shared_attrs)
    return translator.copy (fake_page ('start/', source), set (pages), SITE), translator


class Dictionaries (unittest.TestCase):

    def test_reads_quotes_escapes_concatenation_and_comments (self):
        text = ('/* a comment with \'quotes\' */\n(window.TAPIR_I18N = window.TAPIR_I18N || []).push ({\n'
                "    // one\n    'It\\'s': 'C\\'est',\n"
                '    "A <a href=\\"x/\\">link</a>":\n        "Un <a href=\\"x/\\">lien</a>",\n'
                "    'Long   text\\nhere': 'Erste ' + 'Zeile',\n"
                "    'Last': 'Letzte'\n});\n")
        with tempfile.TemporaryDirectory () as folder:
            path = pathlib.Path (folder) / 'x.js'
            path.write_text (text, encoding='utf-8')
            entries = g.read_dictionary (path)
        self.assertEqual (entries, {"It's": "C'est", 'A <a href="x/">link</a>': 'Un <a href="x/">lien</a>',
                                    'Long text here': 'Erste Zeile', 'Last': 'Letzte'})

    def test_every_dictionary_of_the_site_reads (self):
        for path in sorted ((ROOT / 'docs' / 'assets' / 'i18n').glob ('*/*.js')):
            text = path.read_text (encoding='utf-8')
            # Each entry starts a line with a quoted key; the reader must find as many.
            expected = len ({m[1] for m in re.findall (r'''^\s*(['"])(.*?)(?<!\\)\1\s*:''', text, re.M)})
            self.assertEqual (len (g.read_dictionary (path)), expected, path.name)


class Keys (unittest.TestCase):

    def test_entities_are_read_back_as_the_browser_does (self):
        self.assertEqual (g.browser_html ('A &rarr; B &amp; &lt;C&gt;&nbsp;D'), 'A → B &amp; &lt;C&gt;&nbsp;D')
        self.assertEqual (g.browser_html ('<a href="x?a=1&amp;b=2" title=\'it&#39;s\'>x</a>'),
                          '<a href="x?a=1&amp;b=2" title="it\'s">x</a>')


class Copy (unittest.TestCase):

    def setUp (self):
        self.copy, self.translator = copy_of (PAGE)

    def test_texts_and_attributes_are_translated (self):
        self.assertIn ('<title data-i18n>Loslegen | Tapir</title>', self.copy)
        self.assertIn ('<h1 data-i18n>Jetzt <em>loslegen.</em></h1>', self.copy)
        self.assertIn ('content="Tapir installieren &amp; ein Skript ausführen."', self.copy)
        self.assertIn ('alt="Eine Wand"', self.copy)
        self.assertIn ('<a href="../scripts/">Skripte</a>', self.copy)       # the shared header, unmarked
        self.assertIn ('aria-label="Website"', self.copy)
        self.assertIn ('<p data-i18n>No translation here.</p>', self.copy)
        self.assertEqual (self.translator.missing, ['No translation here.'])

    def test_a_template_is_left_as_it_is (self):
        self.assertIn ('<template><p data-i18n>Get <em>started.</em></p></template>', self.copy)

    def test_links_go_to_copies_or_to_the_english_site (self):
        self.assertIn ('href="../scripts/"', self.copy)                      # /de/scripts/
        self.assertIn ('href="../../tutorials/first-python-script/"', self.copy)
        self.assertIn ('<a href="../docs/#intro">Doku</a>', self.copy)       # in a translation, /de/docs/
        self.assertIn ('href="../../assets/site.css"', self.copy)
        self.assertIn ('src="../../assets/site.js"', self.copy)
        self.assertIn ('src="../../start/shot.png"', self.copy)

    def test_the_head_names_the_copy_and_its_alternates (self):
        self.assertIn ('<html data-lang-page="de" data-lang-path="start/" lang="de"', self.copy)
        self.assertIn ('data-copy="Copy"', self.copy)                        # no translation in this dictionary
        self.assertIn ('<link rel="canonical" href="https://archicad-api.com/de/start/">', self.copy)
        self.assertIn ('<meta property="og:url" content="https://archicad-api.com/de/start/">', self.copy)
        self.assertIn ('<meta property="og:title" content="Loslegen | Tapir">', self.copy)
        self.assertIn ('<meta property="og:locale" content="de_DE">', self.copy)
        self.assertIn ('<link rel="alternate" hreflang="en" href="https://archicad-api.com/start/">', self.copy)
        self.assertIn ('<link rel="alternate" hreflang="zh-Hans" href="https://archicad-api.com/zh/start/">', self.copy)
        self.assertIn ('<link rel="alternate" hreflang="x-default" href="https://archicad-api.com/start/">', self.copy)
        self.assertIn ('"item": "https://archicad-api.com/de/start/"', self.copy)
        self.assertIn ('"name": "Loslegen"', self.copy)
        self.assertNotIn ('lang=([A-Za-z]{2})', self.copy)                   # the script that hides the page


class Site (unittest.TestCase):
    """The copies of the site's own pages, built in memory."""

    @classmethod
    def setUpClass (cls):
        cls.files, _, _ = g.build ()

    def test_every_translated_page_has_a_copy_in_every_language (self):
        codes = [code for code, _ in g.read_site_js ()[0][1:]]
        pages = g.translated_pages ()
        self.assertTrue (pages)
        self.assertEqual (len (self.files), len (pages) * len (codes))
        self.assertNotIn ('archicad-addon/', [p.path for p in pages])       # a reference page stays English

    def test_each_copy_points_to_itself_and_loads_files_that_exist (self):
        docs = ROOT / 'docs'
        for name, content in self.files.items ():
            address = name[:-len ('index.html')]
            self.assertRegex (content, f'<link rel="canonical"[^>]* href="{re.escape (SITE + address)}">', name)
            for link in re.findall (r'<(?:script|link|img)\b[^>]*?\s(?:src|href)="([^"]+)"', content):
                if re.match (r'^[a-z]+:|^#|^/', link):
                    continue
                target = urllib.parse.urlsplit (urllib.parse.urljoin ('https://x/' + address, link)).path
                file = docs / target.lstrip ('/')
                if target.endswith ('/'):
                    file = file / 'index.html'
                self.assertTrue (file.exists () or (docs / target.lstrip ('/')).with_suffix ('').exists (), f'{name}: {link}')


if __name__ == '__main__':
    unittest.main ()
