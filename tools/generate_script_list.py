"""Writes the index of every marketplace script into the Scripts page, in plain HTML.

docs/scripts/index.html shows the scripts in a schedule that scripts.js draws from catalogue.json.
A search engine that does not run the page's code, and a browser that cannot load the catalogue,
see none of it. So the page also holds every script that tools/check_marketplace.py accepts, by
category in the page's order (its #script-categories list), each as a link to its own page
(?s=<slug>) with its one-line summary: the words people search with ("rename views in Archicad")
are then in the page itself. scripts.js hides the index when the schedule appears.

The index is the block between <!-- script-index ... --> and <!-- /script-index --> in the page;
everything else in the page is hand-written. Never edit the block: run this script, which the
weekly release also runs. The category headings are the page's own category names, translated by
its dictionaries; the names and summaries of the scripts stay as their authors wrote them.

Usage: python tools/generate_script_list.py [--check]
  --check  do not write, exit with 1 when the index is out of date
"""

import argparse
import html
import json
import os
import pathlib
import re
import sys

ROOT = pathlib.Path (__file__).resolve ().parent.parent
PAGE = ROOT / 'docs' / 'scripts' / 'index.html'
sys.path.insert (0, str (ROOT / 'tools'))

import check_marketplace  # noqa: E402

BLOCK = re.compile (r'(            <section id="script-index" aria-labelledby="script-index-title">\n)(.*?)(            </section>\n            <!-- /script-index -->)', re.S)
CATEGORY = re.compile (r'<li data-value="([a-z-]+)" data-i18n data-code="[A-Z]+">([^<]+)</li>')


def accepted_listings (root):
    """The listing.json of every marketplace folder check_marketplace.py accepts, as the catalogue."""
    listings = []
    for folder in check_marketplace.script_folders (str (root)):
        if check_marketplace.check_folder (folder):
            continue
        with open (os.path.join (folder, 'listing.json'), encoding='utf-8') as f:
            listings.append (json.load (f))
    return listings


def index_html (listings, categories):
    """The inside of the index section: the head, then one group per category that has scripts."""
    e = html.escape
    out = ['                <div class="sec-head">\n',
           '                    <h2 id="script-index-title" data-i18n>Every <em>script.</em></h2>\n',
           '                    <p data-i18n>Every script shared so far, by category. Open one to see what it does, its screenshots and its code.</p>\n',
           '                </div>\n',
           '                <div class="script-index">\n']
    for value, name in categories:
        scripts = sorted ((l for l in listings if l['category'] == value), key=lambda l: l['name'].lower ())
        if not scripts:
            continue
        out.append ('                    <div>\n')
        out.append (f'                        <h3 data-i18n>{e (name, quote=False)}</h3>\n')
        out.append ('                        <ul>\n')
        for l in scripts:
            out.append (f'                            <li><a href="?s={e (l["slug"])}">{e (l["name"], quote=False)}</a> '
                        f'<span>{e (l["summary"], quote=False)}</span></li>\n')
        out.append ('                        </ul>\n')
        out.append ('                    </div>\n')
    out.append ('                </div>\n')
    return ''.join (out)


def build (page_text, listings):
    """The page with its index written again; exits when the page has no index block."""
    categories = [(value, html.unescape (name)) for value, name in CATEGORY.findall (page_text)]
    match = BLOCK.search (page_text)
    if not match or not categories:
        sys.exit ('generate_script_list.py: docs/scripts/index.html has no script-index block or no #script-categories list')
    unknown = sorted ({l['category'] for l in listings} - {v for v, _ in categories})
    if unknown:
        sys.exit ('generate_script_list.py: categories the page does not list: ' + ', '.join (unknown))
    return page_text[:match.start (2)] + index_html (listings, categories) + page_text[match.end (2):]


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--check', action='store_true', help='exit with 1 when the index is out of date, write nothing')
    args = parser.parse_args ()
    text = PAGE.read_text (encoding='utf-8')
    listings = accepted_listings (ROOT)
    result = build (text, listings)
    if result == text:
        print (f'The script index is up to date ({len (listings)} scripts).')
        return 0
    if args.check:
        print ('The script index of docs/scripts/index.html is out of date: run python tools/generate_script_list.py')
        return 1
    with open (PAGE, 'w', encoding='utf-8', newline='\n') as f:
        f.write (result)
    print (f'Wrote the script index: {len (listings)} scripts.')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
