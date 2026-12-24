"""The open requests people made on a pull request, kept across its heads (claude_pr_review.yml, #4444).

A review of a new head read the diff and forgot what a maintainer had asked for in the conversation (#4415:
a rename asked for twice, blocked on once, then passed). So the review gets the list of what was asked, says
of each what became of it in a marker of its summary, and a step without a model holds it to that.

    review_requests.py collect <repo> <pr number> <out.json>
        writes the comments that may ask for something, each with the state the last review gave it.
    review_requests.py verify <requests.json> <nonce> <verdict>   (this run's comments on stdin)
        prints the verdict that counts, then a line per request that is still open: "<id> <author> <url>".

Who counts: people with write access to the repository, and the tester the bot asked to try the build (the
one its test build comment mentions). Not the pull request's own author, bots, or a `tapir-test:` result,
which the review judges by its rows. Of the threads on lines, a person's unresolved ones; the bot's own are
in threads.json.

The marker:  <!-- claude-review-requests: <nonce> c123=open r45=done t67=none -->
    none     asks for nothing (a report, an answer, a remark)
    open     asked for, and the head does not do it
    done     the head does it
    dropped  withdrawn, or a person with write access said to leave it out or move it to another issue
    outside  outside this pull request; the summary says so and proposes an issue
Once a review said `open`, only `done` closes it, or a later comment by a person with write access or by
who asked, with which `none`, `dropped` and `outside` count too. A request a marker leaves out keeps its state.

Standard library only; every text here was written by people and is only ever data.
"""

import json
import re
import subprocess
import sys

STATES = ('none', 'open', 'done', 'dropped', 'outside')
MARKER = re.compile (r'<!-- claude-review-requests: ([0-9a-f]+)((?: [crt][0-9]+=[a-z]+)*) *-->')
VERDICT = '<!-- claude-review-verdict:'
BOT = 'github-actions[bot]'
ASKED = re.compile (r'<!-- bot-pr-test-build -->\s*@([A-Za-z0-9-]+), ')
WRITERS = ('OWNER', 'MEMBER', 'COLLABORATOR')
MAX_BODY = 6000

THREADS = '''query($owner: String!, $name: String!, $number: Int!, $endCursor: String) {
  repository(owner: $owner, name: $name) { pullRequest(number: $number) {
    reviewThreads(first: 100, after: $endCursor) {
      nodes { isResolved path line comments(first: 100) { nodes {
        fullDatabaseId author { login __typename } authorAssociation body createdAt url } } }
      pageInfo { hasNextPage endCursor } } } } }'''


def states (body, nonce=None):
    """{id: state} of the last marker in a comment (of this nonce, when given); None without one."""
    found = None
    for match in MARKER.finditer (body or ''):
        if nonce is None or match.group (1) == nonce:
            pairs = (pair.split ('=') for pair in match.group (2).split ())
            found = {key: state for key, state in pairs if state in STATES}
    return found


def build (author, comments, reviews, threads, writes):
    """The list for the review. writes (login, association): whether that person has write access."""
    asked = {login.lower () for c in comments if c['user']['login'] == BOT for login in ASKED.findall (c.get ('body') or '')}
    items = []

    def add (key, user, association, body, created, updated, url, **more):
        login = user.get ('login') or ''
        body = (body or '').strip ()
        if (not body or user.get ('type') != 'User' or login == author or body.startswith ('tapir-test:')):
            return
        writer = writes (login, association)
        if writer or login.lower () in asked:
            text = body if len (body) <= MAX_BODY else body[:MAX_BODY] + ' [cut, read the rest at its url]'
            items.append ({'id': key, 'author': login, 'writes': writer, 'created_at': created,
                           'updated_at': updated, 'url': url, 'body': text, **more})

    for c in comments:
        add (f"c{c['id']}", c['user'], c.get ('author_association'), c.get ('body'), c['created_at'],
             c.get ('updated_at') or c['created_at'], c['html_url'])
    for r in reviews:
        if r.get ('state') not in ('DISMISSED', 'PENDING') and r.get ('user'):
            add (f"r{r['id']}", r['user'], r.get ('author_association'), r.get ('body'), r['submitted_at'],
                 r['submitted_at'], r['html_url'])
    for t in threads:
        nodes = t['comments']['nodes']
        if t['isResolved'] or not nodes or not nodes[0].get ('author'):
            continue
        first = nodes[0]
        user = {'login': first['author']['login'], 'type': first['author']['__typename']}
        add (f"t{first['fullDatabaseId']}", user, first.get ('authorAssociation'), first['body'], first['createdAt'],
             first['createdAt'], first['url'], path=t.get ('path'), line=t.get ('line'),
             replies=[{'author': (n.get ('author') or {}).get ('login'), 'created_at': n['createdAt'], 'body': (n['body'] or '')[:MAX_BODY]} for n in nodes[1:]])

    items.sort (key=lambda item: item['created_at'])
    for item in items:
        item.update (before=None, open_since=None)
    # The reviews so far, oldest first, each held to the same rule as this one will be.
    for c in sorted (comments, key=lambda c: c['created_at']):
        if c['user']['login'] != BOT or VERDICT not in (c.get ('body') or ''):
            continue
        now = states (c['body']) or {}
        for item in items:
            if item['id'] not in now:
                continue
            state = after (item, now, items, c['created_at'])
            item['open_since'] = (item['open_since'] or c['created_at']) if state == 'open' else None
            item['before'], item['judged_at'] = state, c['created_at']
    for item in items:
        # One edited since a review judged it is judged again, unless it is open already.
        judged = item.pop ('judged_at', None)
        if judged and item['before'] != 'open' and item['updated_at'] > judged:
            item['before'] = None
    return items


def after (item, now, items, until='9999'):
    """The state of a request after a review at the time `until` whose marker is `now`."""
    state = now.get (item['id'], item['before'])
    if item['before'] != 'open' or state in ('open', 'done'):
        return state
    # Open so far, and the review drops it: only when a person said something since it was found open.
    said = [(other['created_at'], other['writes'] or other['author'] == item['author']) for other in items if other is not item]
    said += [(reply['created_at'], reply['author'] == item['author']) for reply in item.get ('replies', [])]
    said.append ((item['updated_at'], True))
    return state if any (counts and item['open_since'] < at < until for at, counts in said) else 'open'


def still_open (items, now):
    """The items that are open after a review whose marker is `now` ({} when it wrote none)."""
    return [item for item in items if after (item, now, items) == 'open']


def gh (*args):
    return subprocess.run (['gh', 'api', *args], check=True, capture_output=True, text=True).stdout


def pages (path):
    """Every item of a REST list."""
    items = []
    for page in range (1, 101):
        part = json.loads (gh (f"{path}?per_page=100&page={page}"))
        items += part
        if len (part) < 100:
            break
    return items


def collect (repo, number, out):
    pull = json.loads (gh (f'repos/{repo}/pulls/{number}'))
    owner, name = repo.split ('/')
    threads, cursor = [], None
    while True:
        answer = json.loads (gh ('graphql', '-F', f'owner={owner}', '-F', f'name={name}', '-F', f'number={number}',
                                 *(['-f', f'endCursor={cursor}'] if cursor else []), '-f', f'query={THREADS}'))
        part = answer['data']['repository']['pullRequest']['reviewThreads']
        threads += part['nodes']
        if not part['pageInfo']['hasNextPage']:
            break
        cursor = part['pageInfo']['endCursor']
    cache = {}

    def writes (login, association):
        # The workflow's token sees a private member of the organisation as CONTRIBUTOR, so ask.
        if login not in cache:
            try:
                access = json.loads (gh (f'repos/{repo}/collaborators/{login}/permission'))['permission']
                cache[login] = access in ('admin', 'maintain', 'write')
            except (subprocess.CalledProcessError, ValueError, KeyError):
                print (f'::warning::could not read the access of {login}, taking {association}', file=sys.stderr)
                cache[login] = association in WRITERS
        return cache[login]

    items = build (pull['user']['login'], pages (f'repos/{repo}/issues/{number}/comments'),
                   pages (f'repos/{repo}/pulls/{number}/reviews'), threads, writes)
    with open (out, 'w', encoding='utf-8') as f:
        json.dump (items, f, indent=1, ensure_ascii=False)
    print (f"Comments that may ask for something: {len (items)}, open so far: {sum (i['before'] == 'open' for i in items)}, "
           f"not judged yet: {sum (i['before'] is None for i in items)}")


def verify (path, nonce, verdict, bodies):
    with open (path, encoding='utf-8') as f:
        items = json.load (f)
    now = states (bodies, nonce) or {}
    for item in items:
        if item['before'] is None and item['id'] not in now:
            print (f"::warning::the review did not say what became of {item['url']}", file=sys.stderr)
    left = still_open (items, now)
    if verdict == 'clean' and left:
        verdict = 'blocking'
    return verdict, left


def main (argv):
    if len (argv) == 5 and argv[1] == 'collect':
        collect (argv[2], argv[3], argv[4])
    elif len (argv) == 5 and argv[1] == 'verify':
        verdict, left = verify (argv[2], argv[3], argv[4], sys.stdin.read ())
        print (verdict)
        for item in left:
            print (item['id'], item['author'], item['url'])
    else:
        sys.exit (__doc__)


if __name__ == '__main__':
    main (sys.argv)
