"""The Archicad versions a build check off main builds the Mac add-on for.

GitHub runs at most 5 macOS jobs of the organisation at once, so a pull request or a dispatch on a
branch builds the Mac add-on only for the oldest and the newest Archicad in devkits.json (main builds
every version). A Mac user who reported a bug in another version then has no build of the fix to try
(#4013: Archicad 29 on a Mac). Two ways add versions:

- a line `Build on Mac: AC29` (or `Build on Mac: AC28, AC29`) in the pull request's body, which the
  issue bot writes when the issue was reported on a Mac in such a version; at most MAX_FROM_BODY
  versions are added from it, so a pull request never takes more than four of the five Mac jobs;
- the build check's `mac_versions` dispatch input (`29`, `28, 29` or `all`), for a one-off build a
  person starts.

Reads the full Mac matrix (`tools/devkits.py matrix MAC`) on stdin and prints the matrix to build.
The pull request body comes from PR_BODY, the input from MAC_VERSIONS; both are untrusted text, so
only two-digit versions that devkits.json lists are taken from them.

    python3 tools/devkits.py matrix MAC | PR_BODY=... MAC_VERSIONS=... python3 tools/mac_build_versions.py
"""

import json
import os
import re
import sys

MAX_FROM_BODY = 2
BODY_LINE = re.compile (r'^[ \t>*_-]*Build on Mac:[ \t]*(.+)$', re.IGNORECASE | re.MULTILINE)


def BodyVersions (body):
    """The versions the `Build on Mac:` lines of a pull request body name, in their order."""
    versions = []
    for line in BODY_LINE.findall (body or ''):
        for version in re.findall (r'\bAC[ \t]?(\d{2})\b', line, re.IGNORECASE):
            if int (version) not in versions:
                versions.append (int (version))
    return versions


def InputVersions (text):
    """The versions of the mac_versions input: numbers (with or without AC), or None for `all`."""
    text = (text or '').strip ()
    if text.lower () == 'all':
        return None
    return [int (v) for v in re.findall (r'(?<!\d)(\d{2})(?!\d)', text)]


def Select (matrix, body='', inputText=''):
    """The entries of the Mac matrix to build: the oldest and the newest, and the versions asked for."""
    if len (matrix) <= 2:
        return matrix, []
    known = [e['acVersion'] for e in matrix]
    asked = InputVersions (inputText)
    if asked is None:
        return matrix, []
    notes = []
    fromBody = BodyVersions (body)
    unknown = [v for v in asked + fromBody if v not in known]
    for v in unknown:
        notes.append ('AC{} is not in devkits.json: no Mac build for it.'.format (v))
    fromBody = [v for v in fromBody if v in known and v not in (known[0], known[-1])]
    if len (fromBody) > MAX_FROM_BODY:
        notes.append ('"Build on Mac:" names {} versions; only the first {} are built: {}.'.format (
            len (fromBody), MAX_FROM_BODY, ', '.join ('AC{}'.format (v) for v in fromBody[:MAX_FROM_BODY])))
        fromBody = fromBody[:MAX_FROM_BODY]
    wanted = {known[0], known[-1]} | set (fromBody) | {v for v in asked if v in known}
    return [e for e in matrix if e['acVersion'] in wanted], notes


def Main ():
    matrix = json.load (sys.stdin)
    selected, notes = Select (matrix, os.environ.get ('PR_BODY', ''), os.environ.get ('MAC_VERSIONS', ''))
    for note in notes:
        print (note, file=sys.stderr)
    print (json.dumps (selected))


if __name__ == '__main__':
    Main ()
