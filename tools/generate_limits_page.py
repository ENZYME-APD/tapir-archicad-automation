"""Writes the rows of the API limits page and their translations from one small file per row.

The rows of docs/limits/index.html ("What the Archicad API can't do") and their translations in
docs/assets/i18n/<lang>/limits.js used to be edited by hand, and every pull request that added a row
appended to the same lines of the same eight files, so parallel pull requests conflicted. Now each
row is a file of its own:

    docs/limits/rows/<NN>-<area>/area.json        the area's heading: {"en": ..., "de": ..., ...}
    docs/limits/rows/<NN>-<area>/<NNNN>-<slug>.json one row:
        {
          "want":     {"en": "...", "de": "...", "es": ..., "fr": ..., "hi": ..., "it": ..., "ja": ..., "zh": ...},
          "status":   "Not possible" | "Not documented" | "Partly possible" | "Workaround",
          "instead":  {"en": "...", ...the 7 languages},
          "evidence": "... (English only, HTML)",
          "issues":   [1234]
        }

A row with "untranslated": true may lack translations, and shows in English in those languages; only
rows written before the split carry it. A new row has all seven.
The page shows the areas, and the rows in each area, in the order of their file names, so the place
of a row never depends on which pull request merged first: name a new row's file with a number
between its neighbours (or after the last one) and a short slug. Texts are HTML, as in the page.
A "want" or "instead" text that the hand-written part of a language's limits.js already translates
(such as "Nothing yet") needs only its "en".

This script rewrites the page's <tbody> and, in each limits.js, everything after the ROWS_MARKER
line; the rest of both stays hand-written. Never edit those generated parts: edit the row files and
run this script. When two pull requests add rows that sort next to each other, their generated lines
conflict: take either side and run this script again.

Usage: python tools/generate_limits_page.py [--check]
  --check  do not write, exit with 1 when the page or a limits.js is out of date
"""

import argparse
import html
import json
import pathlib
import re
import sys

ROOT = pathlib.Path (__file__).resolve ().parent.parent
PAGE = ROOT / 'docs' / 'limits' / 'index.html'
ROWS = ROOT / 'docs' / 'limits' / 'rows'
I18N = ROOT / 'docs' / 'assets' / 'i18n'
LANGS = ('de', 'es', 'fr', 'hi', 'it', 'ja', 'zh')
PILLS = {'Not possible': ' ro', 'Not documented': ' ro', 'Partly possible': '', 'Workaround': ' chg'}
ISSUE_URL = 'https://github.com/ENZYME-APD/tapir-archicad-automation/issues/'
ROWS_MARKER = ('    // The rows: written by tools/generate_limits_page.py from docs/limits/rows/. '
               'Do not edit below this line.')

BODY = re.compile (r'(                    <tbody>\n)(.*?)(                    </tbody>\n)', re.S)
AREA_DIR = re.compile (r'^\d+-[a-z0-9-]+$')
ROW_FILE = re.compile (r'^\d+-[a-z0-9-]+\.json$')
JS_TAIL = '});\n'

ROW_HTML = '''\
                        <tr>
                            <td class="cell-script" data-label="What people want" data-i18n data-i18n-attrs="data-label">{want}</td>
                            <td data-label="Status" data-i18n-attrs="data-label"><span class="pill{pill}" data-i18n>{status}</span></td>
                            <td class="cell-wide" data-label="What to do instead" data-i18n data-i18n-attrs="data-label">{instead}</td>
                            <td class="cell-wide evidence" data-label="Evidence" data-i18n-attrs="data-label">{evidence}</td>
                            <td data-label="Issue" data-i18n-attrs="data-label">{issues}</td>
                        </tr>
'''
AREA_HTML = '                        <tr class="area"><th colspan="5" scope="colgroup" data-i18n>{name}</th></tr>\n'


def inner_html (text):
    """An HTML text as a browser gives it back as innerHTML, which is what the site's translator
    (assets/site.js) looks up: character references written out (&rsquo; as the character itself),
    except &amp;, &lt;, &gt; and &nbsp;, which innerHTML keeps."""
    parts = re.split (r'(<[^>]*>)', text)
    for i in range (0, len (parts), 2):
        plain = html.unescape (parts[i])
        parts[i] = plain.replace ('&', '&amp;').replace ('<', '&lt;').replace ('>', '&gt;').replace ('\u00a0', '&nbsp;')
    return ''.join (parts)


def key_of (text):
    """A text as the site's translator looks it up: as innerHTML, white space collapsed."""
    return re.sub (r'\s+', ' ', inner_html (text)).strip ()


def read_areas (rows_dir=ROWS):
    """[(area folder name, area dict, [(row file name, row dict)])] in file-name order."""
    areas = []
    for folder in sorted (p for p in rows_dir.iterdir () if p.is_dir ()):
        rows = [(p.name, json.loads (p.read_text (encoding='utf-8')))
                for p in sorted (folder.glob ('*.json')) if p.name != 'area.json']
        areas.append ((folder.name, json.loads ((folder / 'area.json').read_text (encoding='utf-8')), rows))
    return areas


def problems_of (areas, chrome):
    """What is wrong with the row files: a list of messages. chrome: {lang: {key: translation}} of the
    hand-written part of each limits.js."""
    problems = []
    for folder, area, rows in areas:
        if not AREA_DIR.match (folder):
            problems.append (f'{folder}: name an area folder <number>-<slug>, lower case')
        for lang in LANGS:
            if not area.get (lang) and key_of (area.get ('en', '')) not in chrome[lang]:
                problems.append (f'{folder}/area.json: no "{lang}"')
        for name, row in rows:
            where = f'{folder}/{name}'
            if not ROW_FILE.match (name):
                problems.append (f'{where}: name a row file <number>-<slug>.json, lower case')
            unknown = set (row) - {'want', 'status', 'instead', 'evidence', 'issues', 'untranslated'}
            if unknown:
                problems.append (f'{where}: unknown field(s) {sorted (unknown)}')
            if row.get ('status') not in PILLS:
                problems.append (f'{where}: "status" is one of {list (PILLS)}')
            if not isinstance (row.get ('evidence'), str) or not row['evidence'].strip ():
                problems.append (f'{where}: no "evidence"')
            if not isinstance (row.get ('issues'), list) or not all (isinstance (i, int) for i in row['issues']):
                problems.append (f'{where}: "issues" is a list of issue numbers, [] for none')
            for field in ('want', 'instead'):
                texts = row.get (field)
                if not isinstance (texts, dict) or not texts.get ('en'):
                    problems.append (f'{where}: no "{field}" with "en"')
                    continue
                for lang in LANGS:
                    if not texts.get (lang) and key_of (texts['en']) not in chrome[lang] and not row.get ('untranslated'):
                        problems.append (f'{where}: "{field}" has no "{lang}"')
    return problems


def tbody_of (areas):
    out = []
    for i, (folder, area, rows) in enumerate (areas):
        if i:
            out.append ('\n')
        out.append (AREA_HTML.format (name=area['en']))
        for name, row in rows:
            issues = ', '.join (f'<a href="{ISSUE_URL}{n}">#{n}</a>' for n in row['issues']) or '&ndash;'
            out.append (ROW_HTML.format (want=row['want']['en'], pill=PILLS[row['status']], status=row['status'],
                                         instead=row['instead']['en'], evidence=row['evidence'], issues=issues))
    return ''.join (out)


def js_string (text):
    return "'" + text.replace ('\\', '\\\\').replace ("'", "\\'") + "'"


def js_entry (key, value):
    line = f'    {js_string (key)}: {js_string (value)},'
    if len (line) <= 120:
        return line + '\n'
    return f'    {js_string (key)}:\n        {js_string (value)},\n'


def js_rows_of (areas, lang, chrome):
    """The generated part of one language's limits.js: the area headings and row texts that the
    hand-written part does not already translate, each once."""
    out = [ROWS_MARKER + '\n']
    seen = set (chrome)
    for folder, area, rows in areas:
        out.append (f'\n    // {area["en"]}\n')
        for texts in [area] + [row[f] for _, row in rows for f in ('want', 'instead')]:
            key = key_of (texts['en'])
            if key in seen or not texts.get (lang):
                continue
            seen.add (key)
            out.append (js_entry (inner_html (texts['en']), texts[lang]))
    return ''.join (out)


def chrome_of (js_text):
    """{key: translation} of the hand-written part of a limits.js (before the ROWS_MARKER line)."""
    head = js_text.split (ROWS_MARKER, 1)[0]
    entries = {}
    string = r"'((?:[^'\\]|\\.)*)'"
    for match in re.finditer (r'^    ' + string + r':\s*' + string + r',$', head, re.M | re.S):
        unescape = lambda s: re.sub (r'\\(.)', r'\1', s)
        entries[key_of (unescape (match.group (1)))] = unescape (match.group (2))
    return entries


def outputs (root=ROOT):
    """{path: new text} for the page and each limits.js; raises SystemExit on a bad row file."""
    page = root / 'docs' / 'limits' / 'index.html'
    js_paths = {lang: root / 'docs' / 'assets' / 'i18n' / lang / 'limits.js' for lang in LANGS}
    js_texts = {lang: p.read_text (encoding='utf-8') for lang, p in js_paths.items ()}
    for lang, text in js_texts.items ():
        if ROWS_MARKER not in text or not text.endswith (JS_TAIL):
            sys.exit (f'{js_paths[lang]}: has no line\n{ROWS_MARKER}\nor does not end with {JS_TAIL!r}')
    chrome = {lang: chrome_of (text) for lang, text in js_texts.items ()}
    areas = read_areas (root / 'docs' / 'limits' / 'rows')
    problems = problems_of (areas, chrome)
    if problems:
        sys.exit ('docs/limits/rows/:\n  ' + '\n  '.join (problems))
    page_text = page.read_text (encoding='utf-8')
    if not BODY.search (page_text):
        sys.exit (f'{page}: no <tbody> block')
    result = {page: BODY.sub (lambda m: m.group (1) + tbody_of (areas) + m.group (3), page_text, count=1)}
    for lang, text in js_texts.items ():
        head = text.split (ROWS_MARKER, 1)[0]
        result[js_paths[lang]] = head + js_rows_of (areas, lang, chrome[lang]) + JS_TAIL
    return result


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n\n')[0])
    parser.add_argument ('--check', action='store_true', help='exit with 1 when a generated file is out of date')
    args = parser.parse_args ()
    stale = []
    for path, text in outputs ().items ():
        if path.read_text (encoding='utf-8') != text:
            stale.append (path.relative_to (ROOT).as_posix ())
            if not args.check:
                path.write_bytes (text.encode ('utf-8'))
    if args.check and stale:
        print ('Out of date (run python tools/generate_limits_page.py): ' + ', '.join (stale))
        return 1
    print (('Wrote ' + ', '.join (stale)) if stale else 'The limits page and its translations are up to date.')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
