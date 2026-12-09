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

- The lines contributors write about their own work for the Community page
  (docs/community/profiles.json): each GitHub login has at most three lines of plain text, one
  sentence each, at most 200 characters.

It reads the sources, it builds nothing, and it needs no Archicad. Standard library only:

    python tools/check_site_lists.py    # exit 1 and list what to change when a page is behind
"""

import html
import json
import pathlib
import re
import sys

sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parent))

import check_examples
import generate_gh_docs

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
             'commands.md', 'commands/', 'sitemap.xml', 'robots.txt')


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
    errors += check_profiles (PROFILES.read_text (encoding='utf-8'))
    for error in errors:
        print (error)
    if errors:
        print (f'\n{len (errors)} problem(s): a hand-written page of the website is behind the code. '
               'Change the page (and its translations under docs/assets/i18n/, see branding/WEBSITE_STYLE.md) '
               'in this pull request.')
        return 1
    print (f'The website\'s hand-written lists agree with the code: {len (tools)} tool components in the '
           f'Grasshopper guide, links to {len (commands)} commands and {len (components)} components.')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
