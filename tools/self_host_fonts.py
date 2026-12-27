"""Copies the website's fonts from Google Fonts into docs/assets/fonts/, so the site serves them itself.

A page that loads its fonts from Google sends every visitor's IP address to Google. Served from the
site, the fonts reach a visitor from GitHub Pages like the rest of the page, and the browser contacts
no one else for them. This downloads Google's stylesheet for each set below (as a current browser
gets it: woff2 files split by script, each with its unicode-range, so a browser fetches only what the
page's text needs), saves every font file under a readable name, writes the stylesheet with the
files' local addresses, and copies each family's licence (SIL Open Font License, which allows this as
long as the licence goes with the fonts). Run it by hand to change a set; the files are committed.

    python tools/self_host_fonts.py

Standard library only.
"""

import pathlib
import re
import urllib.request

ROOT = pathlib.Path (__file__).resolve ().parent.parent
FONTS = ROOT / 'docs' / 'assets' / 'fonts'

# stylesheet -> Google Fonts css2 query. fonts.css is linked by every page; readable.css is the
# Readable font setting (site.js and each page's first script); devanagari.css is loaded for Hindi.
SETS = {
    'fonts.css': 'family=Inter:wght@400;500;600;700&family=JetBrains+Mono:wght@400;500;700&display=swap',
    'readable.css': 'family=Atkinson+Hyperlegible:ital,wght@0,400;0,700;1,400;1,700&display=swap',
    'devanagari.css': 'family=Noto+Serif+Devanagari:wght@500;700;900&family=Noto+Sans+Devanagari:wght@400;500;600;700&display=swap',
}
# Google serves woff2 with unicode-range only to browsers it knows.
USER_AGENT = 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0 Safari/537.36'
LICENCE_URL = 'https://raw.githubusercontent.com/google/fonts/main/ofl/{folder}/OFL.txt'
FACE = re.compile (r'/\* (?P<subset>[\w-]+) \*/\s*@font-face \{(?P<body>[^}]*)\}')


def fetch (url):
    request = urllib.request.Request (url, headers={'User-Agent': USER_AGENT})
    with urllib.request.urlopen (request, timeout=60) as response:
        return response.read ()


def slug (family):
    return re.sub (r'[^a-z0-9]+', '-', family.lower ()).strip ('-')


def faces (css):
    """[(subset, family, style, weight, url, body)] in the stylesheet's order."""
    found = []
    for match in FACE.finditer (css):
        body = match['body']
        value = lambda name: re.search (name + r":\s*'?([^;']+)'?;", body).group (1)
        found.append ((match['subset'], value ('font-family'), value ('font-style'), value ('font-weight'),
                       re.search (r'url\(([^)]+)\)', body).group (1), body))
    if not found:
        raise ValueError ('Google answered without any @font-face')
    return found


def local_names (found):
    """{url: file name}: family-subset, with the weight when the weights have files of their own."""
    urls = {}
    for subset, family, style, weight, url, _ in found:
        urls.setdefault ((family, subset, style), {}).setdefault (url, []).append (weight)
    names = {}
    for (family, subset, style), files in urls.items ():
        for url, weights in files.items ():
            name = slug (family) + '-' + subset
            if len (files) > 1:
                name += '-' + '-'.join (weights)
            if style != 'normal':
                name += '-' + style
            names[url] = name + '.woff2'
    return names


def main ():
    FONTS.mkdir (parents=True, exist_ok=True)
    kept = set ()
    families = set ()
    for sheet, query in SETS.items ():
        css = fetch ('https://fonts.googleapis.com/css2?' + query).decode ('utf-8')
        found = faces (css)
        names = local_names (found)
        for url, name in names.items ():
            (FONTS / name).write_bytes (fetch (url))
            kept.add (name)
        lines = ['/* Written by tools/self_host_fonts.py from Google Fonts (' + query + '), served from this site',
                 '   so that a visitor\'s browser contacts no one else for them. Licences: *-OFL.txt next to it. */']
        for subset, family, style, weight, url, body in found:
            families.add (family)
            lines.append (f'/* {subset} */')
            lines.append ('@font-face {' + body.replace (url, names[url]).rstrip () + '\n}')
        (FONTS / sheet).write_text ('\n'.join (lines) + '\n', encoding='utf-8', newline='\n')
        kept.add (sheet)
    for family in sorted (families):
        name = slug (family) + '-OFL.txt'
        text = fetch (LICENCE_URL.format (folder=slug (family).replace ('-', ''))).decode ('utf-8')
        (FONTS / name).write_text (text.replace ('\r\n', '\n'), encoding='utf-8', newline='\n')
        kept.add (name)
    for path in FONTS.iterdir ():
        if path.name not in kept:
            path.unlink ()
    print (f'{len (kept)} files in {FONTS.relative_to (ROOT)}')


if __name__ == '__main__':
    main ()
