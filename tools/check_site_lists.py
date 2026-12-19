"""Check that the website's hand-written pages agree with the code.

Generated pages are kept current by their generators; a hand-written page only by the pull
request that changes what it describes. This checks what a script can compare:

- The table of tool components on the Grasshopper guide (docs/grasshopper/index.html,
  "One per Archicad tool"): one row per Archicad tool component of the plugin (an
  ElementToolComponent with its dialog panels, not hidden, not a <Tool>_API twin), in the
  component's group, with the inputs that place it (the component's own inputs, not those
  every tool component has) and what Execute writes (the settings, or only the element ID,
  layer and draw order when the tool has no Modify command).
- The links of the hand-written pages and their translations to a command
  (archicad-addon/#<Command>), a command group (archicad-addon/#group-<group>) or a
  Grasshopper component (grasshopper-components/#<Name>): each must name one that exists. Commands are read from the add-on's sources, not from the
  weekly command reference, so a pull request can link a command it adds.

- The links between the website's pages: every page (an index.html under docs/, not the home page
  or the 404 page) is linked from the text of at least one other page, not only from the header
  or the footer, which are the same on every page, so a reader finds it. Pager
  (docs/pager/, pager.js) counts the links the same way and shows them all.

- The links of each page to its copies for AI assistants: every page that
  tools/generate_llm_files.py writes a Markdown copy of has, in its head, a
  <link rel="alternate" type="text/markdown" href="index.md"> to that copy and one to the site's
  llms.txt, so an AI that lands on any page, not only the home page, finds them.

- The links of the hand-written pages and their translations into this repository on GitHub
  (github.com/ENZYME-APD/tapir-archicad-automation/blob/main/<path> or tree/main/<path>): each path
  must exist on the branch. So must each file a page shows code of (data-code-file, the finder of
  docs/dev/), and the line it starts at (data-code-at) must still be in that file, as
  dev.js finds the line by its text: a pull request that renames, moves or rewrites it
  changes the page too.

- The lines contributors write about their own work for the Community page
  (docs/community/profiles.json): each GitHub login has at most three lines of plain text, one
  sentence each, at most 200 characters.

It reads the sources, it builds nothing, and it needs no Archicad. Standard library only:

    python tools/check_site_lists.py    # exit 1 and list what to change when a page is behind
"""

import html
import html.parser
import json
import pathlib
import re
import sys
import urllib.parse

sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parent))

import check_examples
import generate_gh_docs
import generate_language_pages
import generate_llm_files

ROOT = pathlib.Path (__file__).resolve ().parent.parent
DOCS = ROOT / 'docs'
GUIDE = DOCS / 'grasshopper' / 'index.html'
GUIDE_NAME = 'docs/grasshopper/index.html'

EXECUTE_SETTINGS = 'The settings'
EXECUTE_ID_ONLY = 'Element ID, layer and draw order'

# Files under docs/ that a generator writes: their links come from the code, so they are not
# checked here (the reference pages' data, the copies for AI assistants).
GENERATED = ('archicad-addon/command_definitions.js', 'archicad-addon/common_schema_definitions.js',
             'grasshopper-components/components.js', 'llms.txt', 'llms-full.txt', 'commands.json',
             'commands.md', 'commands/', 'sitemap.xml', 'robots.txt') + tuple (
             # the copies of the pages in other languages (tools/generate_language_pages.py)
             code + '/' for code, _ in generate_language_pages.read_site_js ()[0][1:])


def tool_components (components, plugin):
    """The Archicad tool components the guide lists: name -> (group, placing inputs, has Modify)."""
    tools = [c for c in components
             if 'jsonGroups' in c and not c.get ('hidden') and not c['name'].endswith ('_API')]
    # The inputs every tool component has (ElementGuid, ElementID, the JSON panels, ...) come
    # from ElementToolComponent; what is left places the element.
    shared = set.intersection (*(set (i['name'] for i in c['inputs']) for c in tools)) if tools else set ()
    result = {}
    for c in tools:
        placing = [i['name'] for i in c['inputs'] if i['name'] not in shared and not i['name'].endswith ('_JSON')]
        modify = (plugin.member (c['className'], 'ModifyCommand') or 'null').strip ()
        result[c['name']] = (c['group'], placing, modify != 'null')
    return result


def text_of (cell):
    return html.unescape (re.sub (r'\s+', ' ', re.sub (r'<[^>]+>', '', cell))).strip ()


def guide_rows (page):
    """The rows of the guide's table of tool components: [(name, group, placing inputs, execute text)]."""
    section = re.search (r'<section aria-labelledby="tool-components">(.*?)</section>', page, re.S)
    if not section:
        return None
    rows = []
    for row in re.findall (r'<tr>(.*?)</tr>', section.group (1), re.S):
        cells = re.findall (r'<td\b[^>]*>(.*?)</td>', row, re.S)
        if not cells:
            continue  # the head row
        link = re.search (r'href="\.\./grasshopper-components/#([^"]+)"', cells[0])
        rows.append ((link.group (1) if link else text_of (cells[0]),
                      text_of (cells[1]) if len (cells) > 1 else '',
                      re.findall (r'<code>([^<]+)</code>', cells[2]) if len (cells) > 2 else [],
                      text_of (cells[3]) if len (cells) > 3 else ''))
    return rows


def check_guide (tools, page):
    rows = guide_rows (page)
    if rows is None:
        return [f'{GUIDE_NAME}: the "tool-components" section is missing, so its table cannot be checked.']
    errors = []
    listed = {}
    for name, group, placing, execute in rows:
        if name in listed:
            errors.append (f'{GUIDE_NAME}: {name} has two rows in the tool component table.')
        listed[name] = (group, placing, execute)
        if name not in tools:
            errors.append (f'{GUIDE_NAME}: the tool component table lists {name}, which is not an Archicad tool '
                           'component of the plugin (removed, renamed or hidden?). Remove or rename its row.')
    for name, (group, placing, has_modify) in tools.items ():
        execute = EXECUTE_SETTINGS if has_modify else EXECUTE_ID_ONLY
        if name not in listed:
            errors.append (f'{GUIDE_NAME}: the tool component {name} has no row in the tool component table. Add: '
                           f'Tool {name} (linked to ../grasshopper-components/#{name}), Group "{group}", '
                           f'Placed by {", ".join (placing) or "(nothing)"}, Execute writes "{execute}".')
            continue
        row_group, row_placing, row_execute = listed[name]
        if row_group != group:
            errors.append (f'{GUIDE_NAME}: {name} is in the group "{group}", its row says "{row_group}".')
        if row_placing != placing:
            errors.append (f'{GUIDE_NAME}: {name} is placed by {", ".join (placing) or "(nothing)"}, '
                           f'its row says {", ".join (row_placing) or "(nothing)"}.')
        if row_execute != execute:
            errors.append (f'{GUIDE_NAME}: Execute of {name} writes "{execute}" '
                           f'({"it has" if has_modify else "it has no"} Modify command), its row says "{row_execute}".')
    return errors


def hand_written_pages ():
    for path in sorted (DOCS.rglob ('*')):
        relative = path.relative_to (DOCS).as_posix ()
        if path.suffix not in ('.html', '.js') or any (relative == g or relative.startswith (g) for g in GENERATED):
            continue
        yield relative, path.read_text (encoding='utf-8', errors='replace')


def group_anchor (group):
    """The anchor of a command group in the command reference, as archicad-addon/renderer.js makes it."""
    return 'group-' + re.sub (r'[^a-z0-9]+', '-', group.lower ()).strip ('-')


def check_links (pages, commands, components, groups=()):
    errors = []
    anchors = {group_anchor (g) for g in groups}
    for relative, text in pages:
        for kind, target, names in (('command', 'archicad-addon', commands),
                                    ('Grasshopper component', 'grasshopper-components', components)):
            for name in sorted (set (re.findall (target + r'/#([A-Za-z][A-Za-z0-9_-]*)', text))):
                if target == 'archicad-addon' and name.startswith ('group-'):
                    if name not in anchors:
                        errors.append (f'docs/{relative}: links to the command group {name} ({target}/#{name}), '
                                       f'which does not exist. Link the one that replaced it, or remove the link.')
                elif name not in names:
                    errors.append (f'docs/{relative}: links to the {kind} {name} ({target}/#{name}), '
                                   f'which does not exist. Link the one that replaced it, or remove the link.')
    return errors


SITE = 'https://archicad-api.com/'
# Links in these parts of a page do not count: they are the same on every page (as in pager.js).
SHARED_PARTS = ('site-header', 'site-footer', 'crumb')
# The pages no link needs to lead to.
NOT_LINKED = ('', '404.html')


class TextLinks (html.parser.HTMLParser):
    """The hrefs of the links in a page's own text: not in its header, footer or breadcrumb."""

    def __init__ (self):
        super ().__init__ ()
        self.hrefs = []
        self.skipping = None  # [tag, depth] of the shared part the parser is in

    def handle_starttag (self, tag, attrs):
        attrs = dict (attrs)
        if self.skipping:
            if tag == self.skipping[0]:
                self.skipping[1] += 1
            return
        if set ((attrs.get ('class') or '').split ()) & set (SHARED_PARTS):
            self.skipping = [tag, 1]
        elif tag == 'a' and attrs.get ('href'):
            self.hrefs.append (attrs['href'])

    def handle_endtag (self, tag):
        if self.skipping and tag == self.skipping[0]:
            self.skipping[1] -= 1
            if not self.skipping[1]:
                self.skipping = None


def page_of (href, base):
    """The page a link leads to, as a path from the site's root ('' for the home page), or None for a
    link to a file, another site or the same page's anchors (as pageOf in pager.js)."""
    url = urllib.parse.urlsplit (urllib.parse.urljoin (base, href))
    if url.scheme not in ('http', 'https') or url.netloc != urllib.parse.urlsplit (SITE).netloc:
        return None
    path = url.path.lstrip ('/')
    if path == 'index.html' or path.endswith ('/index.html'):
        path = path[:-len ('index.html')]
    if path.split ('/')[0] == 'assets' or not (path == '' or path.endswith ('/') or path == '404.html'):
        return None
    return path


# The copies of the pages in other languages (tools/generate_language_pages.py): readers reach them
# through the language menu and search engines through their hreflang links, so they are not checked
# as pages of their own.
LANGUAGE_COPIES = {code for code, _ in generate_language_pages.read_site_js ()[0][1:]}


def site_pages ():
    """Every page of the website: path from the site's root -> its HTML."""
    pages = {}
    for index in sorted (DOCS.rglob ('index.html')):
        relative = index.parent.relative_to (DOCS).as_posix ()
        if 'assets' in relative.split ('/') or relative.split ('/')[0] in LANGUAGE_COPIES:
            continue
        pages['' if relative == '.' else relative + '/'] = index.read_text (encoding='utf-8', errors='replace')
    pages['404.html'] = (DOCS / '404.html').read_text (encoding='utf-8', errors='replace')
    return pages


def link_sources (pages):
    """For each page, the other pages whose text links to it."""
    sources = {path: set () for path in pages}
    for path, text in pages.items ():
        parser = TextLinks ()
        parser.feed (text)
        for href in parser.hrefs:
            target = page_of (href, SITE + path)
            if target in sources and target != path:
                sources[target].add (path)
    return sources


REPOSITORY_LINK = re.compile (r'https://github\.com/ENZYME-APD/tapir-archicad-automation/(?:blob|tree)/main/'
                              r'([^"\'#?\s<>)\]]+)')
CODE_TAG = re.compile (r'<[^>]*\bdata-code-file="[^"]*"[^>]*>')
CODE_ATTRIBUTE = re.compile (r'\b(data-code-file|data-code-at)="([^"]*)"')


def check_repository_links (pages, root=ROOT):
    """The paths of the pages' links into this repository, and the files and lines they show code of."""
    errors = []
    for name, text in pages:
        for match in REPOSITORY_LINK.finditer (text):
            path = urllib.parse.unquote (match.group (1)).rstrip ('/')
            if not (root / path).exists ():
                errors.append (f'docs/{name}: links to {path} on GitHub, which this branch does not have. Link to '
                               'where it is now, or take the link out.')
        for tag in CODE_TAG.findall (text):
            attributes = {key: html.unescape (value) for key, value in CODE_ATTRIBUTE.findall (tag)}
            path = attributes.get ('data-code-file', '')
            at = attributes.get ('data-code-at')
            file = root / path
            if not path or not file.is_file ():
                errors.append (f'docs/{name}: shows the code of {path or "(no file)"}, which this branch does not have. '
                               'Point data-code-file to where the file is now.')
            elif at and at not in file.read_text (encoding='utf-8', errors='replace'):
                errors.append (f'docs/{name}: shows {path} from the line with "{at}", which the file no longer has. '
                               'Set data-code-at to the text of the line to start at now.')
    return errors


def check_page_links (pages):
    errors = []
    for path, sources in sorted (link_sources (pages).items ()):
        if path not in NOT_LINKED and not sources:
            name = 'docs/' + (path + 'index.html' if path.endswith ('/') else path)
            errors.append (f'{name}: no other page links to it in its text, only the header or the footer, so readers '
                           'hardly find it. Add a link to it in a sentence of a page that leads there (and translate '
                           'the sentence); https://archicad-api.com/pager/ (Pager) shows which pages link where.')
    return errors


def markdown_link_problems (path, text):
    """What the head of the page at path (from the site's root, '' for the home page) lacks of its
    links to its Markdown copy and to llms.txt."""
    head = text.split ('</head>', 1)[0]
    wanted = {'index.md': ('text/markdown', 'index.md'),
              'llms.txt': ('text/plain', '../' * path.count ('/') + 'llms.txt')}
    missing = []
    for name, (kind, href) in wanted.items ():
        if not re.search (rf'<link rel="alternate" type="{re.escape (kind)}" href="{re.escape (href)}"', head):
            missing.append (f'<link rel="alternate" type="{kind}" href="{href}" title="'
                            + ('This page as Markdown' if name == 'index.md' else 'llms.txt') + '">')
    return missing


def check_markdown_links (pages, copied):
    """copied: the pages tools/generate_llm_files.py writes an index.md of."""
    errors = []
    for path in copied:
        if path not in pages:
            continue
        missing = markdown_link_problems (path, pages[path])
        if missing:
            errors.append (f'docs/{path}index.html: its head does not link its copies for AI assistants. Add after '
                           'the canonical link: ' + ' '.join (missing))
    return errors


PROFILES = DOCS / 'community' / 'profiles.json'
PROFILES_NAME = 'docs/community/profiles.json'
LOGIN = re.compile (r'[A-Za-z0-9](?:[A-Za-z0-9]|-(?=[A-Za-z0-9])){0,38}')
OWN_LINES = 3
OWN_LINE_LENGTH = 200


def check_profiles (text):
    """The contributors' own lines (profiles.json): {"profiles": {login: [line, ...]}}."""
    try:
        profiles = json.loads (text).get ('profiles')
    except (ValueError, AttributeError) as error:
        return [f'{PROFILES_NAME}: not a JSON object ({error}).']
    if not isinstance (profiles, dict):
        return [f'{PROFILES_NAME}: "profiles" must be an object of GitHub login: [lines].']
    errors = []
    for login, lines in profiles.items ():
        where = f'{PROFILES_NAME}, {login}'
        if not LOGIN.fullmatch (login):
            errors.append (f'{where}: not a GitHub login.')
        if not isinstance (lines, list) or not all (isinstance (line, str) for line in lines):
            errors.append (f'{where}: must be a list of lines (strings).')
            continue
        if len (lines) > OWN_LINES:
            errors.append (f'{where}: {len (lines)} lines, at most {OWN_LINES} are shown.')
        for line in lines:
            if not line.strip () or len (line) > OWN_LINE_LENGTH:
                errors.append (f'{where}: each line has 1 to {OWN_LINE_LENGTH} characters: "{line[:40]}"')
            elif re.search (r'<|https?://', line):
                errors.append (f'{where}: plain text only, no HTML or links: "{line[:40]}"')
    return errors


def main ():
    plugin = generate_gh_docs.Plugin (generate_gh_docs.PLUGIN)
    components = generate_gh_docs.build ()
    registered = check_examples.GetRegisteredCommands ()
    commands = {name for _, names in registered for name in names}
    tools = tool_components (components, plugin)
    errors = check_guide (tools, GUIDE.read_text (encoding='utf-8'))
    errors += check_links (hand_written_pages (), commands, {c['name'] for c in components},
                          [group for group, _ in registered])
    errors += check_repository_links (hand_written_pages ())
    errors += check_profiles (PROFILES.read_text (encoding='utf-8'))
    pages = site_pages ()
    errors += check_page_links (pages)
    errors += check_markdown_links (pages, [path for path, _ in generate_llm_files.all_pages ()])
    for error in errors:
        print (error)
    if errors:
        print (f'\n{len (errors)} problem(s): a hand-written page of the website is behind the code. '
               'Change the page (and its translations under docs/assets/i18n/, see branding/WEBSITE_STYLE.md) '
               'in this pull request.')
        return 1
    print (f'The website\'s hand-written lists agree with the code: {len (tools)} tool components in the '
           f'Grasshopper guide, links to {len (commands)} commands and {len (components)} components, '
           f'and each of the {len (pages)} pages linked from another page\'s text.')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
