"""The next issue of Archicad API items for Tapir to use (api_coverage_issues.yml).

The Archicad API coverage (tools/generate_api_coverage.py, https://archicad-api.com/api-coverage/)
lists every function of the DevKits and whether Tapir calls it. An item no rule rules out, that
no open pull request adds and no open issue names, is open. api_coverage_issues.yml hands the open
items to the issue bot one issue at a time, and this script decides which items an issue takes and
what it says. Most open items come with a new Archicad version: the DevKit update adds its
functions, and the next API coverage run lists the new ones as open.

    python3 tools/api_coverage_issue.py next COVERAGE CLOSED OPEN BATCH > body.md
        The body of the next issue, or nothing when no item is left to hand out. COVERAGE is
        api-coverage.json, CLOSED and OPEN JSON lists of the bodies of the workflow's closed and
        open issues: the items a closed issue left unused are skipped (a person looks at those),
        and so are the headers of the items an open issue names, so that two issues' pull requests
        never change the same part of the API at once.

    python3 tools/api_coverage_issue.py left COVERAGE BODY
        The items an issue named (BODY is the file with its body) that Tapir still does not use,
        space-separated; "?" when the body has no list (not this workflow's issue).

Which items: the open ones, by part of the API (the header they are declared in, so a C++ class
and its members, or the functions of one header, stay together), the header with the most items
first, whole headers, up to BATCH items, so that an issue is one pull request: never split into
parts, which conflicted with each other, were tested one after the other and each wrote a release
note line of its own. Small headers share the issue; a header of more than BATCH items gives its
first BATCH items, and the rest get the next issues, one after the other.

Standard library only.
"""

import json
import re
import sys

MARKER = re.compile (r'<!-- api-coverage: ([^>]*?) -->')
LEFT_MARKER = re.compile (r'<!-- api-coverage-left: ([^>]*?) -->')
# Not used on main and not ruled out: an issue's item in one of these is left. Its own issue makes
# it claimed, an open pull request that calls it in progress (the issue waits for that pull request);
# done, merged, skipped or not applicable (a person's rule) are not left.
LEFT = ('open', 'claimed', 'in progress')


def Named (bodies, marker=MARKER):
    names = set ()
    for body in bodies:
        for match in marker.finditer (body or ''):
            names.update (match.group (1).split ())
    return names


def Available (coverage, skip, heldHeaders=frozenset ()):
    """The open items not to skip, by header: [(header, [items])], the header with the most first."""
    byHeader = {}
    for item in coverage['items']:
        if item['status'] == 'open' and item['id'] not in skip and item['header'] not in heldHeaders:
            byHeader.setdefault (item['header'], []).append (item)
    return sorted (byHeader.items (), key=lambda entry: (-len (entry[1]), entry[0]))


def Choose (available, batch):
    """The (header, [items]) pairs of the next issue: whole headers, as many as fit in batch items; a
    first header of more than batch items alone gives its first batch items."""
    chosen = []
    total = 0
    for header, items in available:
        if not chosen and len (items) > batch:
            return [(header, items[:batch])]
        if total + len (items) <= batch:
            chosen.append ((header, items))
            total += len (items)
    return chosen


def Versions (versions):
    if not versions:
        return ''
    return str (versions[0]) if len (versions) == 1 else f'{versions[0]}–{versions[-1]}'


def Cell (text):
    return ' '.join ((text or '').split ()).replace ('|', '\\|')


def Body (chosen, available):
    ids = [item['id'] for _, items in chosen for item in items]
    count = len (ids)
    lines = [f'<!-- api-coverage: {" ".join (ids)} -->']
    rest = '' if count == available else f'; this issue takes {count} of them, the rest get the next one'
    lines.append (f'The [Archicad API coverage](https://archicad-api.com/api-coverage/) lists {available} Archicad API '
                  f'items as open: no Tapir command calls them yet{rest}. Use each item below where a script needs '
                  'what it gives, so that a script or a Grasshopper definition can do what an add-on can.')
    lines.append ('')
    lines.append ('| Item | Archicad | What it does | Declaration |')
    lines.append ('| --- | --- | --- | --- |')
    for _, items in chosen:
        for item in items:
            lines.append (f'| `{item["id"]}` | {Versions (item["versions"])} | {Cell (item["brief"])} | '
                          f'`{Cell (item["declaration"])}` in `{item["header"]}` |')
    lines.append ('')
    lines.append ('All in one pull request, with `Fixes #<this issue>`; never split it into parts:')
    lines.append ('')
    lines.append ('1. **Read what it does.** Read its declaration and comment in the DevKit headers of every version '
                  'that has it, under `archicad-addon/Build/DevKits/AC<version>/Support/`, and the DevKit\'s Examples '
                  'that call it. Search `archicad-addon/Sources/` for the commands that work on the same thing.')
    lines.append ('2. **Put it where a script looks for it** (CLAUDE.md, *Command design*). What it reads belongs in '
                  'the answer of the command that already reads that thing (a field of its shared definition in '
                  '`CommonSchemaDefinitions.json`), what it sets in the command that already writes it (an optional '
                  'parameter, with the API\'s default when left out). Only when no command fits, add one with '
                  '`tools/new_command.py`, with its example (`archicad-addon/Examples/`). Call the function itself: the '
                  'coverage counts an item as used when `archicad-addon/Sources/` calls it.')
    lines.append ('3. **Every supported Archicad version.** The Archicad column says which versions have the item. '
                  'Guard it with `#if ServerMainVers_...` for the versions in `archicad-addon/devkits.json` that lack '
                  'it, as elsewhere, and say in the description from which Archicad on it works.')
    lines.append ('4. **A check that proves it.** Add or extend `archicad-addon/Test/checks/<snake_case command>.json`: '
                  'make what it needs in its own steps, then expect what the item does - the value it reads, or the '
                  'change it makes read back. Testers\' runners run it in Archicad before the pull request is merged. '
                  '`python3 tools/check_examples.py` and `python3 tools/check_contracts.py` must pass.')
    lines.append ('5. **No success when nothing happened.** When Archicad refuses or ignores the call, the command '
                  'returns an error item that says so.')
    lines.append ('6. **An item no command can use.** One that only works inside an add-on (a callback Archicad calls '
                  'later, a dialog or a palette of the add-on\'s own, memory or a resource of the add-on) gets no code: '
                  'say so in a comment on this issue, with the DevKit evidence, and leave it out of the pull request. '
                  'A person then marks it in `tools/api_coverage_rules.json`.')
    lines.append ('7. The pull request ends its commit with a `Release-note:` line naming the command and what a '
                  'script can do now.')
    lines.append ('')
    lines.append ('Opened by `.github/workflows/api_coverage_issues.yml` after the API coverage run. It closes this '
                  'issue once Tapir uses every item above on `main`, or once its pull request is merged or closed: '
                  'the items still unused are then listed for a person, and the next items get the next issue.')
    return '\n'.join (lines) + '\n'


def Next (coverage, closedBodies, batch, openBodies=()):
    named = Named (openBodies)
    skip = Named (closedBodies, LEFT_MARKER) | named
    held = {item['header'] for item in coverage['items'] if item['id'] in named}
    available = Available (coverage, skip, held)
    chosen = Choose (available, batch)
    if not chosen:
        return ''
    return Body (chosen, sum (len (items) for _, items in available))


def Left (coverage, body):
    match = MARKER.search (body or '')
    if not match:
        return ['?']
    status = {item['id']: item['status'] for item in coverage['items']}
    # An item the coverage no longer lists (a DevKit dropped it) is not left for anyone.
    return [i for i in match.group (1).split () if status.get (i) in LEFT]


def Main (argv):
    if len (argv) == 6 and argv[1] == 'next':
        with open (argv[2], encoding='utf-8') as f:
            coverage = json.load (f)
        with open (argv[3], encoding='utf-8') as f:
            closed = json.load (f)
        with open (argv[4], encoding='utf-8') as f:
            openBodies = json.load (f)
        batch = int (argv[5]) if argv[5].isdigit () and int (argv[5]) > 0 else 8
        sys.stdout.write (Next (coverage, closed, batch, openBodies))
        return 0
    if len (argv) == 4 and argv[1] == 'left':
        with open (argv[2], encoding='utf-8') as f:
            coverage = json.load (f)
        with open (argv[3], encoding='utf-8') as f:
            body = f.read ()
        print (' '.join (Left (coverage, body)))
        return 0
    sys.stderr.write (__doc__)
    return 2


if __name__ == '__main__':
    sys.exit (Main (sys.argv))
