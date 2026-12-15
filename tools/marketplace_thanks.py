"""Thank the author of a marketplace script once it is merged and listed (marketplace_thanks.yml).

A merged script got no word: the pull request closed, and its author had to find out alone whether and
where the script was published (#4162). This posts one comment per pull request that added a
marketplace/<slug>/ folder, once the website's catalogue lists the script, so every link in it works:
the script's page on the website, where to find it in Archicad, and its folder.

    git log --first-parent --diff-filter=A --since='14 days ago' --format='commit %H' --name-only \
        -- 'marketplace/*/listing.json' > added.txt
    python3 tools/marketplace_thanks.py --repo OWNER/NAME --added added.txt --catalogue catalogue.json [--dry-run]

--added is that git log of main: the commits of main itself (a merge commit, or a squashed one, so their
date is the merge's, not the day the script was written) that added a listing. --catalogue is
catalogue.json of the site-data branch (tools/generate_catalogue.py). GitHub is read and written with
`gh api`, so GH_TOKEN must be set; --dry-run prints the comments instead of posting them.

Where the comment goes, and to whom:
  - a pull request a person opened: on the pull request, to the listing's author ("github" of listing.json)
    and the person who opened it;
  - the issue bot's pull request (a claude/issue-<n>- branch of this repository, opened by the Actions
    bot): on issue <n>, which is where its author shared or asked for the script and never looked at the
    pull request, to the listing's author and the person who opened the issue. An issue labelled
    script-share is thanked for sharing; any other is told that the script it asked for is there.
Once per pull request: a comment of the Actions bot with MARKER on that pull request or issue means it
was said. A script the catalogue does not list (yet, or because its listing is wrong) is left out, and a
pull request none of whose scripts is listed waits for the next run. At most --max comments per run.

Everything read from GitHub and the catalogue is data: a login is mentioned only when it has the form of
a GitHub login, a script's name is stripped of Markdown and mentions, and a slug has the form
check_marketplace.py allows. Standard library only.
"""

import argparse
import json
import re
import subprocess
import sys

MARKER = '<!-- marketplace-thanks -->'
SITE = 'https://archicad-api.com/'
BOT = 'github-actions[bot]'
SHARE_LABEL = 'script-share'
ADDED = re.compile (r'^marketplace/([a-z0-9]+(?:-[a-z0-9]+)*)/listing\.json$')
COMMIT = re.compile (r'^commit ([0-9a-f]{40})$')
LOGIN = re.compile (r'^[A-Za-z0-9](?:[A-Za-z0-9]|-(?=[A-Za-z0-9])){0,38}$')
BOT_BRANCH = re.compile (r'^claude/issue-([0-9]+)-')
NOT_IN_A_NAME = re.compile (r'[`@<>\[\]()*_|\\#!~]')


def added_listings (log_text):
    """[(commit, [slug, ...]), ...] of the git log in the module docstring, newest commit first."""
    commits = []
    for line in log_text.splitlines ():
        commit = COMMIT.match (line.strip ())
        if commit:
            commits.append ((commit.group (1), []))
            continue
        added = ADDED.match (line.strip ())
        if added and commits and added.group (1) not in commits[-1][1]:
            commits[-1][1].append (added.group (1))
    return [(commit, slugs) for commit, slugs in commits if slugs]


def merged_pull (pulls, commit):
    """The merged pull request that put commit on main, of GitHub's commits/<sha>/pulls; None without one."""
    merged = [pull for pull in pulls if isinstance (pull, dict) and pull.get ('merged_at')]
    for pull in merged:
        if pull.get ('merge_commit_sha') == commit:
            return pull
    return merged[0] if merged else None


def bot_issue_number (pull, repo):
    """The issue an issue bot's pull request was opened for, by its branch; None for anyone else's."""
    head = pull.get ('head') or {}
    branch = BOT_BRANCH.match (head.get ('ref') or '')
    if (pull.get ('user') or {}).get ('login') != BOT or not branch:
        return None
    if ((head.get ('repo') or {}).get ('full_name') or '').lower () != repo.lower ():
        return None
    return int (branch.group (1))


def person (user):
    """The login of a GitHub user who is a person, else None."""
    if not isinstance (user, dict) or user.get ('type') != 'User':
        return None
    return user.get ('login')


def mentions (logins):
    """'@a @b' of the logins that have the form of one, each once (GitHub logins ignore case)."""
    seen, names = set (), []
    for login in logins:
        if isinstance (login, str) and LOGIN.match (login) and login.lower () not in seen:
            seen.add (login.lower ())
            names.append ('@' + login)
    return ' '.join (names)


def plain_name (script):
    name = script.get ('name') if isinstance (script.get ('name'), str) else ''
    return NOT_IN_A_NAME.sub ('', name).strip ()[:60] or script['slug']


def comment_body (repo, scripts, logins, kind, target_is_issue):
    """The comment for the scripts of one pull request (catalogue entries); kind is 'shared' or 'requested'."""
    who = mentions (logins)
    several = len (scripts) > 1
    names = ', '.join (f'**{plain_name (script)}**' for script in scripts)
    if kind == 'shared':
        opening = f'thank you for sharing {names}.'
        opening = f'{who}: {opening}' if who else opening[0].upper () + opening[1:]
    else:
        where = 'this issue' if target_is_issue else 'this pull request'
        opening = f'{names}, the script{"s" if several else ""} {where} asked for, {"are" if several else "is"} ready.'
        opening = f'{who}: {opening}' if who else opening
    lines = [MARKER,
             f'{opening} {"They are" if several else "It is"} merged and in the Tapir script marketplace now, '
             f'where every Tapir user can find and install {"them" if several else "it"}.',
             '']
    tree = f'https://github.com/{repo}/tree/main/marketplace/'
    if several:
        for script in scripts:
            lines.append (f'- **{plain_name (script)}:** {SITE}scripts/?s={script["slug"]} '
                          f'([its files]({tree}{script["slug"]}))')
        lines.append ('- **In Archicad:** *Tapir > Script Manager...*, the *Get scripts* tab')
    else:
        slug = scripts[0]['slug']
        lines += [f'- **On the website:** {SITE}scripts/?s={slug}',
                  '- **In Archicad:** *Tapir > Script Manager...*, the *Get scripts* tab',
                  f'- **Its files:** {tree}{slug}']
    folder = "a script's folder" if several else 'its folder'
    lines += ['',
              f'For a new version later, open a pull request that changes {folder} and '
              'puts the new version first in `versions` of `listing.json` '
              f'([marketplace/README.md](https://github.com/{repo}/blob/main/marketplace/README.md)), '
              'or ask for the change in an issue.',
              '',
              '<sub>Posted by marketplace_thanks.yml, once per pull request.</sub>']
    return '\n'.join (lines) + '\n'


def gh_api (path, method='GET', body=None):
    """GitHub's answer to a REST call through the gh CLI, parsed; raises RuntimeError when it fails."""
    command = ['gh', 'api', '-X', method, path]
    if body is not None:
        command += ['-f', f'body={body}']
    result = subprocess.run (command, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError (f'{method} {path}: {result.stderr.strip ()[:300]}')
    return json.loads (result.stdout) if result.stdout.strip () else None


def all_comments (api, repo, number):
    comments, page = [], 1
    while True:
        part = api (f'repos/{repo}/issues/{number}/comments?per_page=100&page={page}')
        comments.extend (part)
        if len (part) < 100:
            return comments
        page += 1


def already_thanked (comments):
    return any ((comment.get ('user') or {}).get ('login') == BOT and MARKER in (comment.get ('body') or '')
                for comment in comments)


def run (repo, log_text, catalogue, api, maximum=5, dry_run=False, out=print):
    """Post the comments that are due; returns (posted, failed). api is gh_api, or a stand-in in the tests."""
    listed = {script['slug']: script for script in catalogue.get ('scripts', [])
              if isinstance (script, dict) and isinstance (script.get ('slug'), str)}
    posted = failed = 0
    for commit, slugs in added_listings (log_text):
        scripts = [listed[slug] for slug in slugs if slug in listed]
        if not scripts:
            out (f'{commit[:8]}: {", ".join (slugs)} not in the catalogue yet')
            continue
        try:
            pull = merged_pull (api (f'repos/{repo}/commits/{commit}/pulls'), commit)
            if pull is None:
                out (f'{commit[:8]}: no merged pull request added {", ".join (slugs)}')
                continue
            target, kind, opener, on_issue = pull['number'], 'shared', person (pull.get ('user')), False
            issue_number = bot_issue_number (pull, repo)
            if issue_number is not None:
                issue = api (f'repos/{repo}/issues/{issue_number}')
                if 'pull_request' not in issue:
                    labels = [label.get ('name') for label in issue.get ('labels', []) if isinstance (label, dict)]
                    target, opener, on_issue = issue_number, person (issue.get ('user')), True
                    kind = 'shared' if SHARE_LABEL in labels else 'requested'
            if already_thanked (all_comments (api, repo, target)):
                out (f'#{target}: already said for {", ".join (script["slug"] for script in scripts)}')
                continue
            authors = [(script.get ('author') or {}).get ('github') for script in scripts]
            body = comment_body (repo, scripts, authors + [opener], kind, on_issue)
            if dry_run:
                out (f'#{target} would get:\n{body}')
            else:
                api (f'repos/{repo}/issues/{target}/comments', 'POST', body)
                out (f'#{target}: thanked for {", ".join (script["slug"] for script in scripts)}')
            posted += 1
        except (RuntimeError, KeyError, TypeError, ValueError) as error:
            out (f'::warning::{commit[:8]} ({", ".join (slugs)}): {error} - skipped, the next run tries again')
            failed += 1
            continue
        if posted >= maximum:
            out (f'{maximum} comments in this run; the next run goes on')
            break
    return posted, failed


def main ():
    parser = argparse.ArgumentParser (description='Thank the authors of the marketplace scripts merged lately.')
    parser.add_argument ('--repo', required=True, help='OWNER/NAME')
    parser.add_argument ('--added', required=True, help='the git log of added listings (see the module docstring)')
    parser.add_argument ('--catalogue', required=True, help='catalogue.json of the site-data branch')
    parser.add_argument ('--max', type=int, default=5, help='comments per run at most')
    parser.add_argument ('--dry-run', action='store_true', help='print the comments instead of posting them')
    args = parser.parse_args ()
    with open (args.added, encoding='utf-8') as file:
        log_text = file.read ()
    with open (args.catalogue, encoding='utf-8') as file:
        catalogue = json.load (file)
    posted, failed = run (args.repo, log_text, catalogue, gh_api, max (1, args.max), args.dry_run)
    print (f'{posted} comment{"" if posted == 1 else "s"}{" (dry run)" if args.dry_run else ""}, {failed} skipped.')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit (main ())
