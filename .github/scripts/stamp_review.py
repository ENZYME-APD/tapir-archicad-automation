"""Signs the markers of a review's summary with its run's nonce (claude_pr_review.yml).

    stamp_review.py <summary.md> <nonce>

Only a marker with the run's nonce counts, so neither a comment nor another bot run can post a verdict. The
review copied the nonce into its markers itself, until one wrote the head's commit there instead: its verdict
was lost and nothing said so (#4484). Now it writes the markers without one and this adds it, rewriting the file:

    <!-- claude-review-requests: c123=open r45=done -->
    <!-- claude-review-test-blocker: new -->              or #<number>
    <!-- claude-review-verdict: clean -->                 or blocking

The last marker of each kind that stands on a line of its own, outside a code block, is the review's; whatever
it wrote after the state is replaced. Any other one is text it quoted, and is broken up so that nothing reads
it. Prints the verdict it signed, or nothing. Standard library only; the summary is only ever data.
"""

import re
import sys

KINDS = {
    'requests': re.compile (r'(?:[0-9a-f]{12,} +)?((?:[crt][0-9]+=[a-z]+[ ,]*)*)(?:[0-9a-f]{12,})?'),
    'test-blocker': re.compile (r'(new|#[0-9]+)(?: .*)?'),
    'verdict': re.compile (r'(clean|blocking)(?: .*)?'),
}
ALONE = re.compile (r' {0,3}<!-- *claude-review-(requests|test-blocker|verdict): *(.*?) *--> *')
ANY = re.compile (r'<!--(?= *claude-review-(?:requests|test-blocker|verdict):)')
FENCE = re.compile (r' {0,3}(`{3,}|~{3,})')


def stamp (text, nonce):
    """(the signed text, its verdict or '')."""
    lines = text.splitlines ()
    signed, fence = {}, None
    for i, line in enumerate (lines):
        mark = FENCE.match (line)
        if mark and fence is None:
            fence = mark[1]
        elif mark and line.strip () == mark[1] and mark[1][0] == fence[0] and len (mark[1]) >= len (fence):
            fence = None
        elif fence is None:
            found = ALONE.fullmatch (line)
            state = found and KINDS[found[1]].fullmatch (found[2])
            if state:
                signed[found[1]] = (i, state[1])
    marker = {i: (kind, state) for kind, (i, state) in signed.items ()}
    for i, line in enumerate (lines):
        if i not in marker:
            lines[i] = ANY.sub ('<!- -', line)
            continue
        kind, state = marker[i]
        if kind == 'requests':
            state = ' '.join ([nonce] + state.replace (',', ' ').split ())
        else:
            state = f'{state} {nonce}'
        lines[i] = f'<!-- claude-review-{kind}: {state} -->'
    return '\n'.join (lines) + '\n', signed.get ('verdict', (0, ''))[1]


def main (argv):
    if len (argv) != 3 or not re.fullmatch (r'[0-9a-f]{32}', argv[2]):
        sys.exit (__doc__)
    with open (argv[1], encoding='utf-8', errors='replace') as f:
        text, verdict = stamp (f.read (), argv[2])
    with open (argv[1], 'w', encoding='utf-8') as f:
        f.write (text)
    print (verdict)


if __name__ == '__main__':
    main (sys.argv)
