"""Where Archicad stopped in the recent combined test builds (test_bundle.yml), so the next one leaves
out the member whose own check stopped it.

The community test runner tests a combined build in one Archicad session per version. When Archicad
crashes, or stops answering, in a check, every check after it goes untested, and no member passes. The
runner then posts nothing on that member, so its head has no failed test and the next combined build
took it in again: #3834's check crashed Archicad 30 in every combined build for hours (#3761). A member
whose own check (a check file its pull request changes) stopped Archicad in a combined build that held
it at the same head is now tested alone instead, where a crash costs only its own test.

    python3 tools/bundle_stops.py COMMENTS TRUSTED NOW > stops.json
    python3 tools/bundle_stops.py blame STOPS MESSAGES > blame.json

COMMENTS is the combined pull request's comments (GitHub's JSON: user.login, author_association,
created_at, body), TRUSTED the TRUSTED_TESTERS logins (comma or space separated), NOW the current time
(ISO 8601). Prints a JSON list of {"build": the combined build's short SHA, "file": the check file,
"login": the tester}: from trusted testers' results (the repository's owner, members and collaborators,
and TRUSTED_TESTERS, as archicad_test_status.yml counts them) of the last HOURS hours, a row `crash` or
`connection` under a check file. Anyone can post a result, and a stop only ever sends a member to be
tested alone, but an untrusted one is not read either.

blame joins them with the members: MESSAGES is {build: its commit message}, whose "#<number> <head sha>"
lines name the members and their heads (Members; older builds named only the numbers and give none, as a
member may have a new head since). Prints a JSON list of {"number", "sha", "file", "build"}: the member
at that head, in a build where Archicad stopped in that file. test_bundle.yml leaves out a candidate whose
current head is listed with a check file its pull request changes.

Standard library only.
"""

import datetime
import json
import re
import sys

HOURS = 48
TRUSTED_ASSOCIATIONS = ('OWNER', 'MEMBER', 'COLLABORATOR')
STOPPED = ('crash', 'connection')  # the runner's rows for an Archicad that closed or stopped answering
FIRST_LINE = re.compile (r'^tapir-test: AC[0-9]+(?: [A-Z]{2,5})? (?:PASS|FAIL) [0-9]+/[0-9]+ build ([0-9a-f]{7,40}) ')
CHECK_HEADING = re.compile (r'^\*\*(.+?)\*\* \(`([^`]+\.json)`\)\s*$')
OTHER_HEADING = re.compile (r'^\*\*.+\*\*\s*$')
ROW = re.compile (r'^\| (.*?) \| `(.*?)` \| (.*) \|\s*$')
MEMBER_LINE = re.compile (r'^#([0-9]+) ([0-9a-f]{40})$')


def Time (text):
    return datetime.datetime.fromisoformat (text.replace ('Z', '+00:00'))


def Trusted (comment, trustedLogins):
    login = ((comment.get ('user') or {}).get ('login') or '').lower ()
    return (comment.get ('author_association') in TRUSTED_ASSOCIATIONS
            or login in {t.lower () for t in trustedLogins})


def StoppedIn (body):
    """(the build's short SHA, the check files Archicad stopped in) of one result; None for a comment
    that is not one."""
    lines = (body or '').splitlines ()
    match = FIRST_LINE.match (lines[0]) if lines else None
    if not match:
        return None
    files = []
    current = None
    for line in lines[1:]:
        heading = CHECK_HEADING.match (line)
        if heading:
            current = heading.group (2)
            continue
        if OTHER_HEADING.match (line):
            current = None  # a heading without a check file: a stop no check can be blamed for
            continue
        row = ROW.match (line)
        if current and row and row.group (2) in STOPPED and current not in files:
            files.append (current)
    return match.group (1)[:7], files


def Stops (comments, trustedLogins, now, hours=HOURS):
    stops = []
    for comment in comments:
        if not Trusted (comment, trustedLogins):
            continue
        if (now - Time (comment['created_at'])).total_seconds () > hours * 3600:
            continue
        found = StoppedIn (comment.get ('body'))
        if not found:
            continue
        build, files = found
        for file in files:
            stop = {'build': build, 'file': file, 'login': comment['user']['login']}
            if not any (s['build'] == build and s['file'] == file for s in stops):
                stops.append (stop)
    return stops


def Members (message):
    """{number: head sha} of a combined build's commit message."""
    return {match.group (1): match.group (2)
            for match in (MEMBER_LINE.match (line.strip ()) for line in (message or '').splitlines ()) if match}


def Blame (stops, messages):
    blamed = []
    for stop in stops:
        for number, sha in Members (messages.get (stop['build'])).items ():
            blamed.append ({'number': int (number), 'sha': sha, 'file': stop['file'], 'build': stop['build']})
    return blamed


def Main (argv):
    if len (argv) == 4 and argv[1] == 'blame':
        with open (argv[2], encoding='utf-8') as file:
            stops = json.load (file)
        with open (argv[3], encoding='utf-8') as file:
            messages = json.load (file)
        json.dump (Blame (stops, messages), sys.stdout, indent=1)
        sys.stdout.write ('\n')
        return 0
    if len (argv) != 4:
        sys.stderr.write (__doc__)
        return 2
    with open (argv[1], encoding='utf-8') as file:
        comments = json.load (file)
    trusted = [login for login in re.split (r'[,\s]+', argv[2]) if login]
    json.dump (Stops (comments, trusted, Time (argv[3])), sys.stdout, indent=1)
    sys.stdout.write ('\n')
    return 0


if __name__ == '__main__':
    sys.exit (Main (sys.argv))
