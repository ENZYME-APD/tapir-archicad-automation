"""Whether a fix of a test-blocker issue works where the issue fails, when that is only in other languages'
Archicads than the international one (archicad_test_status.yml, auto_merge.sh).

A check that fails on main only in Archicad 26 GER is tested, once fixed, in Archicad 26 GER. No INT pass can
prove that fix and often no tester has that version in INT, so fixes that worked waited for ever for an INT
pass, and one that did not work was "informative only, main fails there too" and nobody looked again.

    blocker_fix.py outcome <issue.json>    (the result comment in the environment's BODY)
        prints "fixed" when the issue's own check ran and passed whole and nothing else fails that main passes,
        "still" when that check still fails, "" when this result cannot tell.
    blocker_fix.py ready <issue.json> <statuses.json>
        prints the archicad-test/* contexts that say so when every Archicad the issue names has the status
        "FIXED #<n> ..., trusted tester", else nothing.

Only an open issue that tools/baseline_failures.py opened counts: by the Actions bot, labelled test-blocker, with
its marker naming the check file, and whose Archicads all have a language, none of them INT. When the issue fails
in INT too, INT decides as everywhere. The Archicads are read from the body: the title is cut at 200 characters,
which can leave out the last one.

Standard library only; the comment and the issue are only ever data.
"""

import json
import os
import re
import sys

BOT = 'github-actions[bot]'
LABEL = 'test-blocker'
MARKER = re.compile (r'\A\s*<!-- baseline-failure: ([\w.-]+\.json) -->')
PLACE = r'Archicad \d{2}(?: [A-Z]{2,8})?'
FAILS_IN = re.compile (rf'fails on `main` itself in ({PLACE}(?:, {PLACE})*):')
RESULT = re.compile (r'tapir-test: AC(\d{2}) ([A-Za-z_-]{2,8}) (PASS|FAIL) \d+/\d+ build [0-9a-f]{7,40} tapir \S+(?: new (\d+))?(?: |$)')


def Blocker (issue):
    """(the check file, {("26", "GER"), ...}) of an issue this script speaks for, else None."""
    labels = {label.get ('name') for label in issue.get ('labels') or []}
    marker = MARKER.match (issue.get ('body') or '')
    where = FAILS_IN.search (issue.get ('body') or '')
    if (issue.get ('state') != 'open' or issue.get ('pull_request') or LABEL not in labels
            or (issue.get ('user') or {}).get ('login') != BOT or not marker or not where):
        return None
    places = {tuple ((name.split () + [''])[1:3]) for name in where[1].split (', ')}
    if any (language in ('', 'INT') for _, language in places):
        return None
    return marker[1], places


def Outcome (issue, body):
    blocker = Blocker (issue)
    lines = body.splitlines ()
    first = RESULT.match (lines[0]) if lines else None
    if blocker is None or first is None:
        return ''
    file, places = blocker
    version, language, verdict, new = first.groups ()
    if (version, language.upper ()) not in places:
        return ''
    # The runner's list of the check files that ran; a check that is not in it, or scored nothing, tells nothing.
    ran = [m for line in lines if (m := re.match (rf'- `{re.escape (file)}`: (\d+) of (\d+) rows passed', line))]
    if len (ran) != 1 or int (ran[0][2]) == 0:
        return ''
    if int (ran[0][1]) < int (ran[0][2]):
        return 'still'
    return 'fixed' if verdict == 'PASS' or new == '0' else ''


def Ready (issue, statuses):
    blocker = Blocker (issue)
    if blocker is None:
        return []
    says = re.compile (rf"FIXED #{int (issue['number'])} \d+/\d+ [A-Z]{{2,8}}, .*, trusted tester")
    fixed = {s.get ('context') for s in statuses
             if str (s.get ('state')).upper () == 'SUCCESS' and says.fullmatch (s.get ('description') or '')}
    needed = {f'archicad-test/AC{version}-{language}' for version, language in blocker[1]}
    return sorted (needed) if needed <= fixed else []


def Read (path):
    with open (path, encoding='utf-8') as file:
        return json.load (file)


if __name__ == '__main__':
    if len (sys.argv) == 3 and sys.argv[1] == 'outcome':
        print (Outcome (Read (sys.argv[2]), os.environ.get ('BODY', '')))
    elif len (sys.argv) == 4 and sys.argv[1] == 'ready':
        print (' '.join (Ready (Read (sys.argv[2]), Read (sys.argv[3]))))
    else:
        sys.exit (__doc__)
