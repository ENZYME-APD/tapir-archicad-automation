"""The test-blocker issues for the checks that fail on main itself (baseline_failure_issues.yml).

The community test runner tests the newest build of main with every check, once a day per tester and
Archicad version, and posts each result on the issue labelled test-baseline (test_bundle.yml keeps it
open). A check that fails there fails in what was merged, in that tester's Archicad version and language:
most often after Graphisoft releases a new Archicad, when something that compiles behaves differently.
This turns those results into work: one test-blocker issue per check file that fails, for the issue bot.

    python3 tools/baseline_failures.py COMMENTS ISSUES TRUSTED MAX NOW > issues.json
    python3 tools/baseline_failures.py --resolved COMMENTS ISSUES TRUSTED > closes.json

COMMENTS is the baseline issue's comments (GitHub's JSON: user.login, author_association, created_at,
body), ISSUES the repository's test-blocker issues (number, state, closed_at, title, body), TRUSTED the
TRUSTED_TESTERS logins (comma or space separated), MAX how many issues to open at most, NOW the current
time (ISO 8601). Prints a JSON list of {"file", "kind", "title", "body"}, the most widespread failure first;
"kind" is "test-blocker" (the workflow hands it to the issue bot) or "language-only" (below: a person's).

Which failures: results of trusted testers only (the repository's owner, members and collaborators, and
TRUSTED_TESTERS, as archicad_test_status.yml counts them), each tester's latest result per Archicad
version and language, if it is at most STALE_HOURS old. A check file counts when it fails there and is
confirmed: it also failed in that tester's result before (same version and language), or in another
tester's latest result. A single run that failed (an Archicad that stopped answering) opens nothing.
Skipped: a check an open issue of this script names, and one whose only rows say it never ran ('scratch
project'). A check that fails only in other languages' Archicad than the international one (LanguageOnly)
gets a "language-only" issue, which the workflow labels so and does not hand to the issue bot: such a
check most often relies on what the international template or library has (a name, a default, an
attribute's place in a list), or a command does something else for that language's users, and the bots'
merges of 7-9 Dec 2026 showed that left to them it gets weakened or gated by language instead. A person
makes the check universal or fixes the command (#4003). After this script's issue for a check was closed,
only results posted after the close count, and they must confirm the failure again (the fix may not
have been in the build a result tested).

--resolved lists the other way round the open issues of this script whose check passes on main again
(Resolved), with the comment to close each with: a fix merged for another issue, or a change of Archicad's
own, often makes one pass before its own pull request is merged, and nothing else would close it.
ISSUES then needs created_at too.

Standard library only.
"""

import datetime
import json
import re
import sys

STALE_HOURS = 72
TRUSTED_ASSOCIATIONS = ('OWNER', 'MEMBER', 'COLLABORATOR')
MARKER = '<!-- baseline-failure: {} -->'
MARKER_RE = re.compile (r'<!-- baseline-failure: ([^ >]+) -->')
FIRST_LINE = re.compile (r'^tapir-test: AC([0-9]+)((?: [A-Z]{2,5})?) (PASS|FAIL) ([0-9]+)/([0-9]+) build ([0-9a-f]{7,40}) tapir (\S+)')
CHECK_HEADING = re.compile (r'^\*\*(.+?)\*\* \(`([^`]+\.json)`\)\s*$')
NEVER_RAN = 'scratch project'  # the runner's row for a check it did not run (project_is_scratch)
ROW = re.compile (r'^\| (.*?) \| `(.*?)` \| (.*) \|\s*$')
RAN = re.compile (r'^- `([^`]+)`: ([0-9]+) of ([0-9]+) rows passed')  # the runner's checks_run list
WAITING = re.compile (r'^- `([^`]+)`: skipped \(until issue ')  # a check its "skip" key took out
STOPPED = 'connection'  # the runner's row for the step Archicad stopped answering at: later checks never ran
FAILURES_CUT = re.compile (r'^\.\.\. and [0-9]+ more failures')
ISSUE_LABEL = re.compile (r'^\| (Archicad [0-9]+(?: [A-Z]{2,5})?) \| ', re.MULTILINE)  # Body's table
RESOLVED_RUNS = 2  # results that pass a blocker's check before it is closed, as two confirm a failure


def Time (text):
    return datetime.datetime.fromisoformat (text.replace ('Z', '+00:00'))


def Parse (comment):
    """A result: {login, created, version, language, verdict, build, tapir, failures: {file: {title, rows}}};
    None for a comment that is not one."""
    lines = (comment.get ('body') or '').splitlines ()
    match = FIRST_LINE.match (lines[0]) if lines else None
    if not match:
        return None
    version, language, verdict, _, _, build, tapir = match.groups ()
    failures = {}
    current = None
    passed, waiting, cut = set (), set (), False
    for line in lines[1:]:
        ran = RAN.match (line)
        if ran and ran.group (2) == ran.group (3) != '0':
            passed.add (ran.group (1))
        skipped = WAITING.match (line)
        if skipped:
            waiting.add (skipped.group (1))
        cut = cut or bool (FAILURES_CUT.match (line))
        heading = CHECK_HEADING.match (line)
        if heading:
            current = failures.setdefault (heading.group (2), {'title': heading.group (1), 'rows': []})
            continue
        row = ROW.match (line)
        if current is not None and row and row.group (1) not in ('step', '---'):
            current['rows'].append ({'step': row.group (1), 'what': row.group (2), 'detail': row.group (3)})
    # A 'scratch project' row says the check never ran, because an earlier one left the project unfit
    # (closed it, left elements): about 120 check files failed only that way after close_project.json
    # closed the runner's project (#3761, #3759). That is the earlier check's failure, not theirs.
    neverRan = {file for file, failure in failures.items () if any (row['what'] == NEVER_RAN for row in failure['rows'])}
    stopped = any (row['what'] == STOPPED for failure in failures.values () for row in failure['rows'])
    for file in list (failures):
        failures[file]['rows'] = [row for row in failures[file]['rows'] if row['what'] != NEVER_RAN]
        if not failures[file]['rows']:
            del failures[file]
    return {'login': comment['user']['login'], 'association': comment.get ('author_association', ''),
            'created': comment['created_at'], 'version': int (version), 'language': language.strip (),
            'verdict': verdict, 'build': build, 'tapir': tapir, 'failures': failures,
            'passed': passed, 'waiting': waiting, 'neverRan': neverRan, 'whole': not stopped and not cut}


def Passes (result, file):
    """Whether a result shows the check file passing: True, False when it fails, None when it cannot tell.
    The list of the files it ran says so (every row passed); without it (cut to fit in one comment), a
    file the failures leave out passed or was skipped, but only in a whole run: one where Archicad
    stopped answering never ran the checks after it, and one whose failures were cut may hide it. A check
    its "skip" key took out until an issue is fixed (listed first, so never cut) tells nothing."""
    if file in result['failures'] or file in result['neverRan']:
        return False
    if file in result.get ('waiting', ()):
        return None
    if file in result['passed'] or result['whole']:
        return True
    return None


def Trusted (result, trustedLogins):
    return (result['association'] in TRUSTED_ASSOCIATIONS
            or result['login'].lower () in {login.lower () for login in trustedLogins})


def Label (result):
    return f"Archicad {result['version']}" + (f" {result['language']}" if result['language'] else '')


def Latest (results, now):
    """Per (tester, version, language): its latest result and the one before, the latest not stale."""
    byKey = {}
    for result in sorted (results, key=lambda r: r['created']):
        byKey.setdefault ((result['login'].lower (), result['version'], result['language']), []).append (result)
    latest = {}
    for key, ordered in byKey.items ():
        if (now - Time (ordered[-1]['created'])).total_seconds () <= STALE_HOURS * 3600:
            latest[key] = (ordered[-1], ordered[-2] if len (ordered) > 1 else None)
    return latest


def Confirmed (latest, after=None):
    """{file: [the latest results that fail it]}, for the files whose failure is confirmed: by the result
    before of the same tester, or by another tester. after: {file: time}, only results after it count."""
    failing = {}
    for result, before in latest.values ():
        for file in result['failures']:
            failing.setdefault (file, []).append ((result, before))
    confirmed = {}
    for file, pairs in failing.items ():
        since = (after or {}).get (file)
        late = lambda r: since is None or Time (r['created']) > since
        pairs = [(r, b) for r, b in pairs if late (r)]
        if len (pairs) > 1 or any (b and late (b) and file in b['failures'] for _, b in pairs):
            confirmed[file] = [result for result, _ in pairs]
    return confirmed


def OpenIssueNames (file, issues):
    """Whether an open test-blocker issue names this check."""
    return any (issue.get ('state') == 'open' and file in (issue.get ('title') or '') + '\n' + (issue.get ('body') or '')
                for issue in issues)


def ClosedAt (issues):
    """{file: when this script's latest issue for it was closed}."""
    closed = {}
    for issue in issues:
        if issue.get ('state') != 'open' and issue.get ('closed_at'):
            for file in MARKER_RE.findall (issue.get ('body') or ''):
                closed[file] = max (closed.get (file, Time (issue['closed_at'])), Time (issue['closed_at']))
    return closed


def Cell (text):
    # The runner's table escapes | already; escape every | once.
    return ' '.join (str (text).split ()).replace ('\\|', '|').replace ('|', '\\|')


def Body (file, failing, passing):
    title = failing[0]['failures'][file]['title']
    where = sorted ({Label (r) for r in failing})
    lines = [MARKER.format (file),
             f"The check **{title}** (`archicad-addon/Test/checks/{file}`) fails on `main` itself in "
             f"{', '.join (where)}: the community test runners' results of `main` on the issue labelled "
             "`test-baseline` say so, confirmed by more than one run.",
             '']
    if passing:
        lines += [f"It passes in {', '.join (sorted (passing))}, so what differs is the Archicad version or language.", '']
    lines += ['| Archicad | Tester | Build of main | Step | Expectation | What Archicad answered |',
              '| --- | --- | --- | --- | --- | --- |']
    for result in sorted (failing, key=lambda r: (r['version'], r['language'], r['login'])):
        for row in result['failures'][file]['rows'][:10]:
            lines.append (f"| {Label (result)} | {result['login']} | {result['build'][:7]} | {Cell (row['step'])} | "
                          f"`{Cell (row['what'])}` | {Cell (row['detail'])[:300]} |")
    lines += ['',
              'Find why, and fix it in one pull request that says `Fixes #<this issue>`:',
              '',
              '1. **The add-on**, when a command does something else in that Archicad version or language: fix the '
              'command, guarded with `#if ServerMainVers_...` where only some versions need it. It must still pass '
              'where it passes now.',
              '2. **The check**, when it relies on something that Archicad version or language does not have (a '
              'name Archicad translates, an attribute or library part of one template): make it independent of '
              'that, keeping what it proves. Never make an expectation weaker, delete a step or skip the check '
              'to get it to pass.',
              '3. **Archicad**, when its API refuses it in that version: the command returns an error item that '
              'says so (CLAUDE.md, *Command design*), the check expects that error there (`minArchicad` or a '
              'step of its own), and the limits page gets a row with the DevKit evidence (a file in '
              '`docs/limits/rows/`, then `python tools/generate_limits_page.py`).',
              '',
              "The runners test a pull request that fixes an open `test-blocker` issue before the others, and "
              "the next results of `main` show whether it is gone. A `Release-fix:` line names the command when "
              "users could hit it.",
              '',
              'Opened by `.github/workflows/baseline_failure_issues.yml` from the test baseline.']
    return f"{title} fails on main in {', '.join (where)}"[:200], '\n'.join (lines) + '\n'


INTERNATIONAL = 'INT'


def LanguageBody (file, failing, passing):
    """The issue of a check that fails on main only in another language's Archicad than INTERNATIONAL: for a
    person, not the issue bot. The same table as Body, with what to look for and what never to do."""
    title, body = Body (file, failing, passing)
    where = sorted ({Label (r) for r in failing})
    head, _, rest = body.partition ('Find why, and fix it in one pull request')
    table = head.rstrip ()
    lines = [table, '',
             f"It fails only in {', '.join (where)}, the international Archicad passes it. Either:", '',
             '1. **The check relies on the international template or library** (a translated name such as a '
             "library part's or a layer's, a default of a tool such as a window's marker or a door's size, the "
             "template's Nth attribute, how many sections or stories the template has, an English text Archicad "
             'writes): make it universal, keeping what it proves. It makes or sets what it relies on, and finds '
             'things by what it made (`save`), by GUID or by type, never by position, count or a localized name.',
             '2. **A command does something else for users of that language** (it looks something up by its '
             'English name, reads a localized text): fix the command; its users hit it.', '',
             'Never make an expectation weaker, delete a step, add `skipInLanguage` or gate the check by language '
             'to get it to pass (CLAUDE.md, *Checks: never weaken to pass*).', '',
             'Labelled `language-only` and left to a person: the issue bot is not started on it (#4003).', '',
             'Opened by `.github/workflows/baseline_failure_issues.yml` from the test baseline.']
    return f"{title} (only in {', '.join (where)})"[:200], '\n'.join (lines) + '\n'


def LanguageOnly (file, failing, results):
    """Whether a check fails only because of the language of the testers' Archicad: every result that fails
    it is of another language than INTERNATIONAL, and none of those languages passes it in another Archicad
    version either (when German Archicad 29 passes what German Archicad 30 fails, the version is the cause,
    which still gets an issue). results: every result that can tell, newest of each tester first or not."""
    languages = {r['language'].upper () for r in failing}
    if not languages or '' in languages or INTERNATIONAL in languages:
        return False
    failingVersions = {(r['language'].upper (), r['version']) for r in failing}
    return not any (r['language'].upper () == language and (language, r['version']) not in failingVersions
                    and Passes (r, file)
                    for r in results for language in languages)


def Plan (comments, issues, trustedLogins, maximum, now):
    results = [r for r in (Parse (c) for c in comments) if r and Trusted (r, trustedLogins)]
    latest = Latest (results, now)
    # After its issue was closed, a check's failure counts only when results after the close confirm it.
    confirmed = Confirmed (latest, ClosedAt (issues))
    plans = []
    for file, failing in sorted (confirmed.items (), key=lambda item: (-len (item[1]), item[0])):
        if OpenIssueNames (file, issues):
            continue
        failingLabels = {Label (r) for r in failing}
        passing = {Label (r) for r, _ in latest.values () if file not in r['failures']} - failingLabels
        if LanguageOnly (file, failing, [r for r, _ in latest.values ()]):
            title, body = LanguageBody (file, failing, passing)
            plans.append ({'file': file, 'kind': 'language-only', 'title': title, 'body': body})
        else:
            title, body = Body (file, failing, passing)
            plans.append ({'file': file, 'kind': 'test-blocker', 'title': title, 'body': body})
        if len (plans) >= maximum:
            break
    return plans


def Resolved (comments, issues, trustedLogins):
    """The open issues of this script whose check passes on main again: [{number, file, comment}].
    Only results posted after the issue was opened count. In every Archicad version and language its
    table names, the latest result of each tester that can tell must pass the check, at least one there;
    RESOLVED_RUNS results there must pass it in all, as a single run opens nothing either; and no tester's
    latest result fails it anywhere else (it may have moved to another version). A failure that
    comes back is found again: results after the close must confirm it (ClosedAt), and it gets an issue."""
    results = sorted ((r for r in (Parse (c) for c in comments) if r and Trusted (r, trustedLogins)),
                      key=lambda r: r['created'])
    resolved = []
    for issue in issues:
        files = MARKER_RE.findall (issue.get ('body') or '')
        labels = sorted (set (ISSUE_LABEL.findall (issue.get ('body') or '')))
        if issue.get ('state') != 'open' or len (files) != 1 or not labels or not issue.get ('created_at'):
            continue
        file, opened = files[0], Time (issue['created_at'])
        latest, passes = {}, []
        for result in results:
            verdict = Passes (result, file)
            if Time (result['created']) > opened and verdict is not None:
                latest[(Label (result), result['login'].lower ())] = (verdict, result)
                if verdict and Label (result) in labels:
                    passes.append (result)
        there = {key: value for key, value in latest.items () if key[0] in labels}
        if (len (passes) < RESOLVED_RUNS or {label for label, _ in there} != set (labels)
                or not all (verdict for verdict, _ in latest.values ())):
            continue
        rows = [f"| {Label (r)} | {r['login']} | {r['build'][:7]} | {r['created'][:16].replace ('T', ' ')} |"
                for _, r in sorted (there.values (), key=lambda item: (Label (item[1]), item[1]['login']))]
        comment = '\n'.join ([
            f"`{file}` passes on `main` again in {', '.join (labels)}, where this issue found it failing: the "
            f"community test runners' results of `main` since it was opened say so, {len (passes)} of them.",
            '', '| Archicad | Tester | Build of main | Posted (UTC) |', '| --- | --- | --- | --- |', *rows, '',
            'So it is closed. If the check fails there again, results after this close have to confirm it, '
            'and a new issue is opened. A pull request that only fixes this issue may have nothing left to do.',
            '', 'Closed by `.github/workflows/baseline_failure_issues.yml` from the test baseline.'])
        resolved.append ({'number': issue['number'], 'file': file, 'comment': comment + '\n'})
    return resolved


def Main (argv):
    if len (argv) == 5 and argv[1] == '--resolved':
        with open (argv[2], encoding='utf-8') as f:
            comments = json.load (f)
        with open (argv[3], encoding='utf-8') as f:
            issues = json.load (f)
        trusted = [login for login in re.split (r'[\s,]+', argv[4]) if login]
        json.dump (Resolved (comments, issues, trusted), sys.stdout, indent=1)
        sys.stdout.write ('\n')
        return 0
    if len (argv) != 6:
        sys.stderr.write (__doc__)
        return 2
    with open (argv[1], encoding='utf-8') as f:
        comments = json.load (f)
    with open (argv[2], encoding='utf-8') as f:
        issues = json.load (f)
    trusted = [login for login in re.split (r'[\s,]+', argv[3]) if login]
    maximum = int (argv[4]) if argv[4].isdigit () else 3
    json.dump (Plan (comments, issues, trusted, maximum, Time (argv[5])), sys.stdout, indent=1)
    sys.stdout.write ('\n')
    return 0


if __name__ == '__main__':
    sys.exit (Main (sys.argv))
