"""Write community.json, the counts the Community page (docs/community/) draws.

Only counts are collected, never the text of a message. The format is described at the top of
docs/community/community.js; this script writes:

    {"version": 1,
     "generatedAt": "2026-11-06T03:17:00Z",
     "months": [{"month": "2022-07", "commits": 98, "issuesOpened": 3, "pullRequestsMerged": 0,
                 "discordMessages": 41, "discordMembers": 12}, ...],
     "totals": {"commits": ..., "discordMessages": ..., "discordMembers": ...,
                "discordMembersChange": {"diff": 23, "days": 30}, "participants": ...},
     "topContributors": [{"name": "...", "login": "...", "commits": ..., "reports": ..., "tests": ...,
                          "since": "2023-04", "releases": 31,
                          "commands": {"built": {"count": 37, "areas": ["elements", ...]}, "asked": {...}},
                          "components": {"built": 3, "asked": 1}, "scripts": [...], "highlights": [...],
                          "parts": ["addon", "grasshopper", ...], "assisted": 85,
                          "pulls": {"count": 24, "largest": [{"number": 2968, "title": "..."}, ...]},
                          "role": "maintainer" | "contributor" | "member", "maintainerSince": "2025-03"}, ...],
     "memberHistory": [{"date": "2026-11-06", "members": 637}, ...]}

Sources, each optional: a series that cannot be read is left out of every month, so the page
hides it instead of drawing it wrong.
  - commits per month and per author: `git log` of the checkout (needs the full history),
    without merge commits and without bots (Claude, github-actions and names ending in [bot]).
    A person who committed under several names or addresses counts once, under the name of most
    of their commits: names that differ only in case, accents, punctuation or word order, and
    names with a shared address (a GitHub no-reply address by its account) are one person.
    The top contributors and participants also count the people in a commit's Co-authored-by
    trailers (bots and AI assistants left out), so the issue bot's commits credit the reporter;
    a co-author who also committed is the same person, by the same rules.
  - top contributors: per person their commits (co-authors included, as above), their reports
    (issues they opened that a merged pull request closed with a closing keyword, "Fixes #12")
    and their tests (pull requests they posted a community test runner result on, a comment
    starting with "tapir-test:"), ranked by the three together; the page shows each separately.
    "login" is their GitHub account: from a GitHub no-reply address, else from GitHub's own
    link of the commit's author address to an account (the commits API), and the same account
    on several names is one person. Reports and tests are counted by account, so a person who
    only reports or tests is listed under their login.
  - issues opened and pull requests merged per month: the GitHub REST API (GITHUB_TOKEN).
  - Discord messages per month (people, not bots): the history of every text and announcement
    channel the bot can read, and of the threads in them and in forum channels. Discord members
    per month: the members still in the server, by the month they joined (people who left are
    not counted), which needs the bot's Server Members Intent.
    The current member count falls back to the server's public invite. The bot token is read
    from DISCORD_STATS_TOKEN, else DISCORD_BOT_TOKEN. The server is the one the bot is in
    (DISCORD_GUILD_ID picks one if it is in several); without a token, the invite DISCORD_INVITE
    (default: the one the site links to) gives the server's member count.
  - discordMembersChange compares today's count with the one stored about 30 days earlier in
    memberHistory, carried over from the previous community.json (--previous).
  - participants: distinct people who, in the last 365 days, committed, opened an issue or a
    pull request, or posted on Discord (each platform's name; bots left out).

The current, unfinished month is left out of months.

Reading only what changed: with --state, the previous run's community-state.json (written with
--state-out), a run reads from GitHub only the issues, pull requests and comments updated since a
day before the last run, looks up only the commit addresses it has not seen, and reads from Discord
only the channels and threads with a message newer than the last one read, from that message on,
and the threads archived since. Everything else comes from the state:

    {"version": 1,
     "github": {"readAt", "fullAt", "items": {"<number>": {"created", "login", "pull", "closed",
                "merged", "fixes"}}, "tests": {"<login>": [<pull request>, ...]},
                "logins": {"<address hash>": "<login>" or ""}},
     "discord": {"readAt", "fullAt", "guild", "key", "months": {"2026-11": 512, ...},
                 "newest": {"<channel or thread id>": "<newest message id read>"},
                 "authors": {"<author key>": "<day of their last message>"}}}

Each part is read again in full when it is missing, unusable (another Discord server or token),
or its last full read ("fullAt") is more than FULL_READ_DAYS old, or with --full; that puts right
what reading only the changes cannot see: a deleted message or issue, an edited comment, an address
linked to an account later. A part whose reading failed keeps its previous readAt, so the next run
reads what it missed. No id or address is stored: a Discord author is a hash of their id keyed with
the bot token (author_key), a commit address a hash of it (address_digest); the GitHub logins are
the public ones of the issues and pull requests. Discord authors are kept AUTHOR_DAYS after their
last message, for the participants of the last year.

    python tools/generate_community_data.py --repo ENZYME-APD/tapir-archicad-automation \
        --previous previous.json --state previous-state.json --state-out out/community-state.json \
        --out out/community.json
"""

import argparse
import collections
import datetime
import fnmatch
import glob
import hashlib
import hmac
import json
import os
import re
import subprocess
import sys
import time
import unicodedata
import urllib.error
import urllib.request

GITHUB_API = 'https://api.github.com'
DISCORD_API = 'https://discord.com/api/v10'
USER_AGENT = 'TapirCommunityData (https://github.com/ENZYME-APD/tapir-archicad-automation, 1.0)'
HISTORY_DAYS = 400
# The invite the site links to (docs/), for the member count when there is no bot token.
DEFAULT_INVITE = 'NAnSennmpY'
BOT_NAME = re.compile (r'(\[bot\]$|^claude$|^github-actions$|^dependabot)', re.I)


def now ():
    return datetime.datetime.now (datetime.timezone.utc)


def month_of (timestamp):
    return timestamp[:7]


def request_json (url, headers, retries=5):
    request = urllib.request.Request (url, headers=dict (headers, **{'User-Agent': USER_AGENT}))
    for attempt in range (retries + 1):
        try:
            with urllib.request.urlopen (request, timeout=60) as response:
                return json.load (response), response.headers
        except urllib.error.HTTPError as error:
            # Discord answers 429 with retry_after; GitHub names its wait in Retry-After.
            if error.code in (403, 429) and attempt < retries:
                body = error.read ().decode ('utf-8', 'replace')
                wait = error.headers.get ('Retry-After') or ''
                try:
                    wait = float (json.loads (body).get ('retry_after', wait or 0))
                except (ValueError, AttributeError):
                    wait = float (wait) if wait.replace ('.', '', 1).isdigit () else 0
                if error.code == 429 or 'rate limit' in body.lower ():
                    time.sleep (min (max (wait, 1), 120) + 0.5)
                    continue
            raise


# ---- git ----

# A co-author that is a bot or an AI assistant. Claude adds itself as a co-author under several
# names ("Claude", "Claude Opus 5.5", ...) but always with an @anthropic.com address, so it is
# known by its address: a person whose name starts with Claude still counts.
BOT_COAUTHOR = re.compile (r'(\[bot\]|^github-actions\b|^dependabot|@anthropic\.com>?$)', re.I)


# A GitHub no-reply address, old (login@...) or new (id+login@...): the same account either way.
NOREPLY_EMAIL = re.compile (r'^(?:\d+\+)?([^@]+)@users\.noreply\.github\.com$', re.I)
# GitHub accounts that are one person, each to the account the person is shown under: a tester who
# posted community test results from two accounts, both from German Archicads. Lower case on the left.
SAME_PERSON = {'stef-anl': 'Ste-Fan-L'}


def one_account (login):
    """The account a person's counts go to: login, or their other account in SAME_PERSON."""
    return SAME_PERSON.get (login.lower (), login)


# Addresses that many people share, so they never tie two names together.
SHARED_EMAILS = {'', 'none', 'noreply@github.com', 'you@example.com', 'root@localhost'}


def email_key (email):
    """The account an author address stands for, or None for an address many people share."""
    email = email.strip ().lower ()
    if email in SHARED_EMAILS or '@' not in email:
        return None
    noreply = NOREPLY_EMAIL.match (email)
    return 'github:' + noreply.group (1) if noreply else 'email:' + email


def name_key (name):
    """A name with case, accents, punctuation and word order left out: "Barancsuk Ádám" is "Ádám Barancsuk"."""
    plain = ''.join (c for c in unicodedata.normalize ('NFKD', name.casefold ()) if not unicodedata.combining (c))
    words = re.findall (r'[a-z0-9]+', plain)
    return 'name:' + ' '.join (sorted (words)) if words else None


def group_authors (authors, coauthors=()):
    """{(name, email): display name}: one name for every name and address that belong to one person.

    authors is (date, name, email) per commit, coauthors the same per Co-authored-by trailer. Two
    entries are one person when they share an address (a GitHub no-reply address counts by its
    account) or a name, the same up to case, accents, punctuation and word order. The person is
    shown under the name they made most commits with, the newer one on a tie; a person who never
    committed, under the name of most of their trailers. .mailmap still wins for commit authors:
    git log has applied it already."""
    parent = {}

    def find (key):
        parent.setdefault (key, key)
        while parent[key] != key:
            parent[key] = parent[parent[key]]
            key = parent[key]
        return key

    def group_of (name, email):
        return find (name_key (name) or email_key (email) or 'raw:' + name)

    entries = list (authors) + list (coauthors)
    for _, name, email in entries:
        keys = [key for key in (name_key (name), email_key (email)) if key]
        for key in keys[1:]:
            parent[find (key)] = find (keys[0])

    def names_by_group (source):
        counts = collections.defaultdict (collections.Counter)
        newest = {}
        for date, name, email in source:
            group = group_of (name, email)
            counts[group][name] += 1
            newest[(group, name)] = max (date, newest.get ((group, name), ''))
        return {group: max (names, key=lambda name: (names[name], newest[(group, name)])) for group, names in counts.items ()}

    shown = names_by_group (coauthors)
    shown.update (names_by_group (authors))
    return {(name, email): shown[group_of (name, email)] for _, name, email in entries}


def read_commits ():
    """The commits of the checkout: (commits, credits, addresses, samples, credited).

    commits is (date, author) of every commit by a person, merges and bots left out. credits is
    (date, name) of everyone a commit credits: its author when a person, and each person in its
    Co-authored-by trailers, so a commit the issue bot made for someone's issue credits the
    person who reported it. The commit counts use commits; the contributors use credits.
    Each person is counted once, under one name, whatever names and addresses their commits and
    trailers carry (see group_authors), so nobody needs a .mailmap line to be counted once.
    addresses is {name: set of their email_key values}, which link a name to a GitHub account;
    samples is {email_key: a commit authored with that address}, merge commits included (as
    GitHub links the addresses of every commit of the default branch), to look the account up.
    credited is {commit hash: (the names it credits, whether a person wrote it)}, for what each
    person brought (achievements): the co-authors of a bot's commit asked for it, they did not write it."""
    output = subprocess.run (['git', 'log', '--no-merges',
                              '--format=%H%x09%aI%x09%aN%x09%aE%x09%(trailers:key=Co-authored-by,valueonly,separator=%x1f)%x1e'],
                             capture_output=True, text=True, check=True).stdout
    records = []
    samples = {}
    for record in output.split ('\x1e'):
        sha, _, rest = record.strip ('\n').partition ('\t')
        date, _, rest = rest.partition ('\t')
        name, _, rest = rest.partition ('\t')
        email, _, trailers = rest.partition ('\t')
        if not date:
            continue
        name = name.strip ()
        author = (date, name, email.strip ()) if name and not BOT_NAME.search (name) else None
        coauthors = []
        for value in trailers.split ('\x1f'):
            value = value.strip ()
            co_name, _, co_email = value.partition ('<')
            co_name = co_name.strip ()
            if co_name and not BOT_COAUTHOR.search (value):
                coauthors.append ((date, co_name, co_email.rstrip ('>').strip ()))
        records.append ((sha, author, coauthors))

    for line in subprocess.run (['git', 'log', '--format=%H%x09%aE'], capture_output=True, text=True, check=True).stdout.splitlines ():
        sha, _, email = line.partition ('\t')
        if email_key (email):
            samples.setdefault (email_key (email), sha)
    shown = group_authors ([author for _, author, _ in records if author],
                           [coauthor for _, _, coauthors in records for coauthor in coauthors])
    commits, credits = [], []
    credited = {}
    addresses = collections.defaultdict (set)
    for sha, author, coauthors in records:
        names = []
        if author:
            commits.append ((author[0], shown[author[1:]]))
        for date, name, email in ([author] if author else []) + coauthors:
            if email_key (email):
                addresses[shown[(name, email)]].add (email_key (email))
            if shown[(name, email)] not in names:
                names.append (shown[(name, email)])
                credits.append ((date, shown[(name, email)]))
        credited[sha] = (names, bool (author))
    return commits, credits, addresses, samples, credited


# What a contributor's work brought, for their profile on the Community page.
ADDON_MAIN = 'archicad-addon/Sources/AddOnMain.cpp'
REGISTERED = re.compile (r'RegisterCommand<(\w+?)Command>')
COMMAND_GROUP = re.compile (r'CommandGroup\s+\w+\s*\(\s*"([^"]+)"')
COMPONENTS = 'grasshopper-plugin/TapirGrasshopperPlugin/Components'
# The command groups of AddOnMain.cpp in the plain words of a profile ("for elements, properties
# and MEP"); community.js translates them. A group not listed here is left out of the words.
AREA_OF_GROUP = {
    'Application Commands': 'Archicad and the add-on', 'Project Commands': 'projects',
    'Custom Data Commands': 'custom data', 'Element Commands': 'elements', 'Element grouping Commands': 'groups',
    'Favorites Commands': 'favorites', 'Property Commands': 'properties', 'Classification Commands': 'classifications',
    'Attribute Commands': 'attributes', 'IFC Commands': 'IFC', 'Library Commands': 'library parts',
    'Teamwork Commands': 'Teamwork', 'Navigator Commands': 'views, layouts and the Navigator',
    'Graphic Override Commands': 'graphic overrides', 'Issue Management Commands': 'issues and BCF',
    'Revision Management Commands': 'revisions', 'Design Options Commands': 'design options',
    'Keynote Commands': 'keynotes', 'Project Data Commands': 'project data', 'MEP Commands': 'MEP',
    'MEP Commands (extended)': 'MEP', 'Analytical Commands': 'structural analysis',
    'Solid Element Operation Commands': 'solid element operations', 'Script UI Commands': 'script dialogs',
    'Developer Commands': 'developer tools'}
# The parts of the repository a person worked on, by the first path prefix that matches a changed
# file; community.js shows them in words ("Archicad Add-On (C++)").
PARTS = [('archicad-addon/Installer/', 'installer'), ('archicad-addon/Test/', 'tests'),
         ('archicad-addon/Examples/', 'scripts'), ('archicad-addon/Workflows/', 'scripts'),
         ('archicad-addon/', 'addon'), ('grasshopper-plugin/', 'grasshopper'), ('builtin-scripts/', 'scripts'),
         ('marketplace/', 'scripts'), ('tools/community-test-runner/', 'tests'), ('tools/', 'automation'),
         ('.github/', 'automation'), ('docs/', 'website'), ('branding/', 'website')]
PROFILE_AREAS = 3       # the command areas named in a line
PROFILE_HIGHLIGHTS = 2  # the Release-highlight lines in a profile, newest first
PROFILE_PARTS = 4       # the parts of the repository named, most commits first


def is_component (path):
    """Whether the file is a component a user places: it has a ComponentGuid and its class is not an
    abstract base the others derive from (ElementToolComponent, AbsTeamworkBaseComponent)."""
    try:
        with open (path, encoding='utf-8-sig') as file:
            text = file.read ()
    except OSError:
        return False
    name = re.escape (os.path.basename (path)[:-len ('.cs')])
    return 'ComponentGuid' in text and not re.search (r'\babstract\s+(?:partial\s+)?class\s+' + name + r'\b', text)


def git_lines (*args):
    return subprocess.run (['git', *args], capture_output=True, text=True, check=True).stdout


def command_groups ():
    """{command: its group} of the commands AddOnMain.cpp registers today."""
    groups = {}
    if os.path.exists (ADDON_MAIN):
        with open (ADDON_MAIN, encoding='utf-8') as file:
            group = None
            for line in file:
                found = COMMAND_GROUP.search (line)
                if found:
                    group = found[1]
                for name in REGISTERED.findall (line):
                    groups[name] = group
    return groups


def first_commits ():
    """({command: the commit that first registered it}, {component: the commit that first added its file}).
    A component is its file name: a file moved to another folder (git would see a rename, hence
    --no-renames: a delete and an add) keeps the commit that first added it."""
    commands = {}
    for record in git_lines ('log', '--reverse', '--no-merges', '--format=%x1e%H', '-p', '-U0', '--', ADDON_MAIN).split ('\x1e')[1:]:
        sha, _, diff = record.partition ('\n')
        for line in diff.splitlines ():
            if line.startswith ('+'):
                for name in REGISTERED.findall (line):
                    commands.setdefault (name, sha.strip ())
    components = {}
    for record in git_lines ('log', '--reverse', '--no-merges', '--no-renames', '--diff-filter=A', '--name-only',
                             '--format=%x1e%H', '--', COMPONENTS).split ('\x1e')[1:]:
        sha, _, names = record.partition ('\n')
        for path in names.split ():
            components.setdefault (os.path.basename (path), sha.strip ())
    return commands, components


def releases_of_commits ():
    """{commit: the release tag that first shipped it}, from the version tags (1.2.3) oldest first."""
    tags = [tag for tag in git_lines ('tag', '--sort=creatordate').split () if re.fullmatch (r'v?\d+\.\d+\.\d+', tag)]
    shipped = {}
    previous = None
    for tag in tags:
        for sha in git_lines ('rev-list', tag, *(['^' + previous] if previous else [])).split ():
            shipped.setdefault (sha, tag)
        previous = tag
    return shipped


def part_of (path):
    for prefix, part in PARTS:
        if path.startswith (prefix):
            return part
    return None


PULL_MERGE = re.compile (r'Merge pull request #(\d+) from ')
PULL_SQUASH = re.compile (r'^(.*) \(#(\d+)\)$')
PROFILE_PULLS = 3       # the largest merged pull requests a profile names
# A commit written with an AI assistant: authored by one, or with one in a Co-authored-by trailer (as
# Claude Code and Copilot sign their commits). A commit an assistant wrote without saying so is not
# found, so the share a profile gives is a lower bound.
AI_AUTHOR = re.compile (r'^(claude|claude\[bot\]|copilot|github copilot|copilot-swe-agent(\[bot\])?|codex|devin(-ai-integration)?(\[bot\])?|cursor agent)$', re.I)
AI_COAUTHOR = re.compile (r'@anthropic\.com|\bclaude\b|\bcopilot\b|@openai\.com|\bcodex\b|\bdevin\b|@cursor\.(com|sh)|\bcursoragent\b', re.I)
# What users get, where a pull request's size is measured: the add-on, its installer, the scripts, the
# Grasshopper plugin and the website (tests, tools and CI left out, as a bulk change there is not the
# work a reader looks for).
USER_FACING = ('archicad-addon/Sources/', 'archicad-addon/Installer/', 'builtin-scripts/', 'grasshopper-plugin/',
               'marketplace/', 'docs/')


def generated_patterns ():
    """The paths .gitattributes marks linguist-generated: a tool writes them, so their lines are no one's work."""
    patterns = []
    if os.path.exists ('.gitattributes'):
        with open ('.gitattributes', encoding='utf-8') as file:
            for line in file:
                parts = line.split ()
                if len (parts) >= 2 and not parts[0].startswith ('#') and 'linguist-generated' in parts[1:]:
                    patterns.append (parts[0])
    return patterns


def pull_requests ():
    """{number: {"title", "lines", "commits"}} of the pull requests merged into the checkout's branch, from
    its first-parent history: a "Merge pull request #N" commit (title: its body's first line) or a squash
    commit "Title (#N)". "commits" are the commits it brought (the merge included), "lines" the lines it
    added to what users get (USER_FACING), generated files left out (removed lines too: a clean-up is
    not the largest work)."""
    parents = {}
    for line in git_lines ('rev-list', '--parents', 'HEAD').splitlines ():
        sha, *rest = line.split ()
        parents[sha] = rest
    generated = generated_patterns ()
    entries = []
    for record in git_lines ('log', '--first-parent', '-m', '--numstat', '--format=%x01%H%x02%s%x02%b%x03').split ('\x01')[1:]:
        head, _, stats = record.partition ('\x03')
        sha, subject, body = (head.split ('\x02') + ['', ''])[:3]
        lines = 0
        for stat in stats.splitlines ():
            added, _, rest = stat.partition ('\t')
            _, _, path = rest.partition ('\t')
            if added.isdigit () and path.startswith (USER_FACING) and not any (fnmatch.fnmatch (path, g) for g in generated):
                lines += int (added)
        entries.append ((sha, subject, body, lines))
    pulls, seen = {}, set ()
    for sha, subject, body, lines in reversed (entries):  # oldest first, so each commit goes to the first that brought it
        brought, stack = set (), [sha]
        while stack:
            commit = stack.pop ()
            if commit in seen or commit in brought:
                continue
            brought.add (commit)
            stack += parents.get (commit, [])
        seen |= brought
        merge, squash = PULL_MERGE.match (subject), PULL_SQUASH.match (subject)
        if merge:
            title = next ((line.strip () for line in body.splitlines () if line.strip ()), '')
            pulls[int (merge[1])] = {'title': title, 'lines': lines, 'commits': brought}
        elif squash:
            pulls[int (squash[2])] = {'title': squash[1].strip (), 'lines': lines, 'commits': brought}
    return pulls


def achievements (credited, pulls=None, authors=None):
    """{name: profile} of what each person's work brought, from the commits that credit them (credited,
    from read_commits), and of the merged pull requests (pulls, from pull_requests; authors, {number: the
    login of the person who opened it}): everything a person's pull request brought is theirs, "@<login>"
    in the result, even when its commits name no one (work done with an assistant such as Claude Code).
    A profile has:
      commands, components: {"built": [...], "asked": [...]}, the JSON commands and Grasshopper components
        there today, by the commit that first added them (the command's RegisterCommand line in
        AddOnMain.cpp, the component's *Component.cs file). "built" when a person wrote that commit (its
        author and co-authors), "asked" for the co-authors of a bot's commit: the person whose issue the
        bot built it for.
      groups: {"built": {group: commands}, "asked": {...}}, the command groups of those commands.
      highlights: the Release-highlight lines of their commits, and of the merges of their commits,
        newest first, without the lines a later Release-withdraw took back (release_notes.py's reading).
      releases: the release tags that shipped a commit of theirs.
      parts: {part (PARTS): {commits}} of the commits they wrote.
      written, assisted: the commits they wrote (built), and those of them an AI assistant wrote or co-wrote
        (AI_AUTHOR, AI_COAUTHOR).
      pulls (only "@<login>"): {"count": merged pull requests, "largest": [(lines, number, title), ...]}.
    Abstract base classes of the plugin are not components."""
    import release_notes
    found = collections.defaultdict (lambda: {'commands': {'built': [], 'asked': []}, 'components': {'built': [], 'asked': []},
                                              'groups': {'built': collections.Counter (), 'asked': collections.Counter ()},
                                              'highlights': [], 'releases': set (),
                                              'parts': collections.defaultdict (set), 'written': set (), 'assisted': set ()})
    pulls, authors = pulls or {}, authors or {}
    opener = {}
    for number, pull in pulls.items ():
        login = authors.get (number)
        if login and not BOT_NAME.search (login):
            for commit in pull['commits']:
                opener[commit] = '@' + one_account (login).lower ()
            found['@' + one_account (login).lower ()].setdefault ('largest', []).append ((pull['lines'], number, pull['title']))
    for number, login in authors.items ():
        if login and not BOT_NAME.search (login):
            entry = found['@' + one_account (login).lower ()]
            entry['merged'] = entry.get ('merged', 0) + 1

    def people (sha):
        """(the people who wrote the commit, the people who asked for it)."""
        names, by_person = credited.get (sha, ((), False))
        built, asked = (list (names), []) if by_person else ([], list (names))
        if sha in opener and opener[sha] not in built:
            built.append (opener[sha])
        return built, asked

    groups = command_groups ()
    commands, components = first_commits ()
    tracked = {path for path in git_lines ('ls-files', COMPONENTS).split () if path.endswith ('Component.cs') and is_component (path)}
    items = [('commands', name, sha) for name, sha in commands.items () if name in groups]
    tracked = {os.path.basename (path) for path in tracked}
    items += [('components', name[:-len ('Component.cs')], sha) for name, sha in components.items () if name in tracked]
    for kind, name, sha in items:
        for role, names in zip (('built', 'asked'), people (sha)):
            for person in names:
                found[person][kind][role].append (name)
                if kind == 'commands':
                    found[person]['groups'][role][groups[name]] += 1
    shipped = releases_of_commits ()
    lines, withdrawn = [], []
    for record in git_lines ('log', '--no-merges', '--name-only',
                             '--format=%x01%H%x02%an%x02%(trailers:key=Co-authored-by,valueonly,separator=%x1f)%x03').split ('\x01')[1:]:
        head, _, files = record.partition ('\x03')
        sha, author, coauthors = (head.split ('\x02') + ['', ''])[:3]
        assisted = bool (AI_AUTHOR.match (author.strip ()) or AI_COAUTHOR.search (coauthors))
        built, asked = people (sha)
        for person in built + asked:
            if sha in shipped:
                found[person]['releases'].add (shipped[sha])
        for person in built:
            found[person]['written'].add (sha)
            if assisted:
                found[person]['assisted'].add (sha)
            for part in {part_of (path) for path in files.split ()} - {None}:
                found[person]['parts'][part].add (sha)
    # Highlights, merges included: a person may write one in GitHub's merge dialog (CLAUDE.md). A merge's
    # highlight is credited to the people its merged commits credit, not to whoever merged.
    for record in git_lines ('log', '--format=%x01%H %P%x02%B').split ('\x01')[1:]:
        shas, _, message = record.partition ('\x02')
        sha, *parents = shas.split ()
        for key, value in release_notes.TrailersOf (message, ['Release-highlight', 'Release-withdraw']):
            if key == 'Release-withdraw':
                withdrawn += [w.lower () for w in value.replace (',', ' ').split () if release_notes.WITHDRAW.match (w.lower ())]
            else:
                note = release_notes.CleanNote (value)
                if note and note.lower () not in ('none', 'n/a'):
                    lines.append ((sha, parents, note))
    for sha, parents, note in lines:  # newest first, as git log gives them
        if any (sha.startswith (prefix) for prefix in withdrawn):
            continue
        merged = [sha] if len (parents) < 2 else git_lines ('rev-list', '--no-merges', parents[1], '^' + parents[0]).split ()
        credit = []
        for commit in merged:
            built, asked = people (commit)
            credit += [name for name in built + asked if name not in credit]
        for person in credit:
            if note not in found[person]['highlights']:
                found[person]['highlights'].append (note)
    return dict (found)


def marketplace_authors ():
    """{GitHub login, lowercase: [script names]} of the marketplace scripts, from their listing.json."""
    scripts = collections.defaultdict (list)
    for path in sorted (glob.glob ('marketplace/*/listing.json')):
        try:
            with open (path, encoding='utf-8') as file:
                listing = json.load (file)
        except (OSError, ValueError):
            continue
        login = ((listing.get ('author') or {}).get ('github') or '') if isinstance (listing, dict) else ''
        if isinstance (login, str) and login and isinstance (listing.get ('name'), str):
            scripts[login.lower ()].append (listing['name'])
    return dict (scripts)


# ---- GitHub ----

# The first line of a community test runner result (tools/community-test-runner, RESULT_MARKER).
TEST_RESULT_MARKER = 'tapir-test:'
# A closing keyword with the issue it closes: "Fixes #12", "closes: owner/repo#12" or the issue's URL.
CLOSING_REFERENCE = re.compile (r'\b(?:close[sd]?|fix(?:e[sd])?|resolve[sd]?):?\s+'
                                r'(?:https://github\.com/([\w.-]+/[\w.-]+)/issues/|([\w.-]+/[\w.-]+)#|#)(\d+)\b', re.I)

def github_pages (repo, path):
    headers = {'Accept': 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28'}
    if os.environ.get ('GITHUB_TOKEN'):
        headers['Authorization'] = 'Bearer ' + os.environ['GITHUB_TOKEN']
    page, result = 1, []
    while True:
        chunk, _ = request_json (f'{GITHUB_API}/repos/{repo}/{path}&per_page=100&page={page}', headers)
        result += chunk
        if len (chunk) < 100:
            return result
        page += 1


def read_items (repo, previous=None, since=None):
    """{number: item} of every issue and pull request, the few fields the counts need:
    {"created", "login"} and, only when they are true or not empty, "pull", "closed", "merged" (when
    a pull request was merged), "fixes" (the issues of this repository a merged pull request
    names after a closing keyword in its body) and "association" (GitHub's author_association of
    its author when it was read: OWNER, MEMBER, COLLABORATOR, CONTRIBUTOR, ...). With the items of the previous run, only those
    updated since `since` (an ISO time) are read again."""
    items = dict (previous or {})
    path = 'issues?state=all&sort=updated&direction=asc' + (f'&since={since}' if since else '')
    for item in github_pages (repo, path):
        pull = item.get ('pull_request')
        merged = pull.get ('merged_at') if pull else None
        fixes = set ()
        if merged:
            for url_repo, short_repo, number in CLOSING_REFERENCE.findall (item.get ('body') or ''):
                other = url_repo or short_repo
                if not other or other.lower () == repo.lower ():
                    fixes.add (int (number))
        entry = {'created': item['created_at'], 'login': (item.get ('user') or {}).get ('login') or '',
                 'pull': bool (pull), 'closed': item.get ('state') == 'closed', 'merged': merged, 'fixes': sorted (fixes),
                 'association': item.get ('author_association') or ''}
        items[str (item['number'])] = {key: value for key, value in entry.items () if value}
    return items


def read_github (items):
    """(issues opened, pull requests merged, pull request authors, reports) from read_items."""
    opened = [(i['created'], i['login']) for i in items.values () if not i.get ('pull') and i.get ('login')]
    pull_authors = [(i['created'], i['login']) for i in items.values () if i.get ('pull') and i.get ('login')]
    merged = [i['merged'] for i in items.values () if i.get ('merged')]
    return opened, merged, pull_authors, count_reports (items)


def count_reports (items):
    """{login: issues they opened that a merged pull request closed}: closed issues named after a
    closing keyword in the body of a merged pull request of this repository. Bots left out."""
    fixed = {n for i in items.values () if i.get ('merged') for n in i.get ('fixes', [])}
    issues = [items[str (n)] for n in fixed if str (n) in items]
    reports = collections.Counter (i['login'] for i in issues if not i.get ('pull') and i.get ('closed')
                                   and i.get ('login') and not BOT_NAME.search (i['login']))
    return dict (reports)


def count_tests (repo, previous=None, since=None):
    """{login: sorted numbers of the pull requests they posted a community test runner result on}.
    Bots left out. With the previous run's, only comments updated since `since` are read."""
    tested = collections.defaultdict (set)
    for login, numbers in (previous or {}).items ():
        tested[login].update (numbers)
    path = 'issues/comments?sort=created&direction=asc' + (f'&since={since}' if since else '')
    for comment in github_pages (repo, path):
        login = (comment.get ('user') or {}).get ('login')
        if login and not BOT_NAME.search (login) and (comment.get ('body') or '').startswith (TEST_RESULT_MARKER):
            tested[login].add (int (comment['issue_url'].rsplit ('/', 1)[-1]))
    return {login: sorted (numbers) for login, numbers in tested.items ()}


def address_digest (key):
    """An author address as the state keeps it: hashed, so the file lists no address."""
    return hashlib.sha256 (key.encode ()).hexdigest ()[:16]


def commit_logins (repo, samples, known=None):
    """({email_key: GitHub login}, {address digest: login, or '' for none}) for the author
    addresses of samples, as GitHub links a commit's address to an account (an address a person
    added to their account). Each address is looked up once, by one commit it authored; known
    holds the previous run's answers."""
    headers = {'Accept': 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28'}
    if os.environ.get ('GITHUB_TOKEN'):
        headers['Authorization'] = 'Bearer ' + os.environ['GITHUB_TOKEN']
    answers = dict (known or {})
    logins = {}
    for key, sha in samples.items ():
        digest = address_digest (key)
        if digest not in answers:
            try:
                commit, _ = request_json (f'{GITHUB_API}/repos/{repo}/commits/{sha}', headers)
            except urllib.error.HTTPError as error:
                if error.code not in (404, 422):  # a commit GitHub does not have: no account
                    raise
                commit = {}
            answers[digest] = (commit.get ('author') or {}).get ('login') or ''
        if answers[digest]:
            logins[key] = answers[digest]
    return logins, answers


# Who may merge, as the workflows count it (archicad_test_status.yml, auto_merge.sh, baseline_failures.py):
# the repository's owner, the organisation's members and the collaborators.
MAINTAINER_ASSOCIATIONS = ('OWNER', 'MEMBER', 'COLLABORATOR')


def associations (items):
    """{login, lowercase: author_association} from each person's newest issue or pull request that
    carries one (read_items): GitHub gives where they stand at the time it was read."""
    found = {}
    for item in sorted (items.values (), key=lambda i: i.get ('created', '')):
        if item.get ('login') and item.get ('association'):
            found[item['login'].lower ()] = item['association']
    return found


# Who may merge: write access to the repository (its permission, as auto_merge.sh reads it). GitHub's
# author_association says MEMBER only to a token that sees the organisation's private memberships, which
# the workflow's own does not, so it is the fallback when the permission cannot be read.
WRITE_PERMISSIONS = ('admin', 'maintain', 'write')


def write_access (repo, logins):
    """{login, lowercase: True or False} of whether each login has write access to the repository; a
    login whose permission could not be read is left out."""
    headers = {'Accept': 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28'}
    if os.environ.get ('GITHUB_TOKEN'):
        headers['Authorization'] = 'Bearer ' + os.environ['GITHUB_TOKEN']
    found = {}
    for login in sorted ({login.lower () for login in logins if login}):
        try:
            answer, _ = request_json (f'{GITHUB_API}/repos/{repo}/collaborators/{login}/permission', headers)
        except (urllib.error.URLError, ValueError) as error:
            print (f'Permission of {login} not read: {error}', file=sys.stderr)
            continue
        found[login] = answer.get ('permission') in WRITE_PERMISSIONS
    return found


def pull_merges ():
    """[(month, address key)] of the "Merge pull request #N" commits, oldest first: who merged a pull
    request (GitHub writes the merge with the merging person as its author), for "maintainer since".
    Auto-merge's merges are the Actions bot's, so they name no one."""
    merges = []
    for line in git_lines ('log', '--merges', '--reverse', '--grep=^Merge pull request #', '--format=%aI%x09%aE').splitlines ():
        date, _, email = line.partition ('\t')
        if email_key (email) and not BOT_COAUTHOR.search (email):
            merges.append ((date[:7], email_key (email)))
    return merges


def top_contributors (credits, addresses, logins, reports, tests, count=40, brought=None, scripts=None,
                      roles=None, merges=None, writers=None):
    """[{"name", "login", "commits", "reports", "tests", and their profile}] of the count people with the
    most of the three together. A name gets the login its addresses link to; names on one login are one
    person, shown under the name with the most commits, and their profile joins what each name brought.
    Reports and tests are matched by login, and the accounts of SAME_PERSON are one person.

    The profile, each key only when there is something in it, from brought (achievements) and scripts
    (marketplace_authors): "since", the month of their first credited commit; "releases", how many
    releases shipped a commit of theirs; "commands", {"built": {"count", "areas"}, "asked": {...}} with the
    PROFILE_AREAS command areas (AREA_OF_GROUP) with the most of them; "components", {"built": n,
    "asked": n}; "scripts", the names of their marketplace scripts; "highlights", the newest
    PROFILE_HIGHLIGHTS Release-highlight lines; "parts", the parts of the repository (PARTS) they
    wrote at least 3 commits and a twentieth of their commits in, the most first; "assisted", the percentage
    of the commits they wrote that an AI assistant wrote or co-wrote (with 3 commits or more); and "pulls", {"count":
    their merged pull requests, "largest": [{"number", "title"}] of the PROFILE_PULLS with the most lines}.
    What a pull request brought is its opener's (achievements), so brought is looked up by each name
    and by "@<login>".

    And "role": "maintainer" when they have write access (writers, from write_access), or, for a login
    whose access was not read, when their GitHub association (roles, from associations) is one of
    MAINTAINER_ASSOCIATIONS, with "maintainerSince", the month of the first pull request they merged
    (merges, from pull_merges: by the addresses of their names and their login's no-reply
    address); else "contributor" when a commit or a merged pull request credits them; else "member"
    (they reported or tested). Without roles (GitHub not read) no person has a role."""
    people = {}

    def person (key, name):
        return people.setdefault (key, {'name': name, 'login': None, 'commits': 0, 'reports': 0, 'tests': 0, 'shownBy': -1,
                                         'since': None, 'names': []})

    first_month = {}
    for date, name in credits:
        first_month[name] = min (first_month.get (name, date[:7]), date[:7])
    for name, commits in collections.Counter (name for _, name in credits).items ():
        linked = sorted ({key[len ('github:'):] for key in addresses.get (name, ()) if key.startswith ('github:')} |
                         {logins[key] for key in addresses.get (name, ()) if key in logins})
        linked = sorted ({one_account (login) for login in linked if not BOT_NAME.search (login)})
        # A name on several accounts: the account named like the person, else the first.
        login = next ((l for l in linked if name_key (l) == name_key (name)), linked[0] if linked else None)
        entry = person ('login:' + login.lower () if login else 'name:' + name, name)
        entry['login'] = login
        entry['commits'] += commits
        entry['names'].append (name)
        if commits > entry['shownBy']:
            entry['name'], entry['shownBy'] = name, commits
        if first_month.get (name) and (not entry['since'] or first_month[name] < entry['since']):
            entry['since'] = first_month[name]
    for counts, field in ((reports, 'reports'), (tests, 'tests')):
        for login, value in counts.items ():
            login = one_account (login)
            entry = person ('login:' + login.lower (), login)
            entry['login'] = entry['login'] or login
            entry[field] += value
    ranked = sorted (people.values (), key=lambda p: (-(p['commits'] + p['reports'] + p['tests']), -p['commits'], p['name'].lower ()))
    top = []
    for p in ranked[:count]:
        entry = {'name': p['name']}
        if p['login']:
            entry['login'] = p['login']
        entry.update ({field: p[field] for field in ('commits', 'reports', 'tests')})
        keys = p['names'] + (['@' + one_account (p['login']).lower ()] if p['login'] else [])
        entry.update (profile_of ([(brought or {}).get (key) for key in keys], p['since'],
                                  (scripts or {}).get ((p['login'] or '').lower ())))
        if roles is not None:
            entry.update (role_of (p, entry, roles, merges or [], addresses, writers or {}))
        top.append (entry)
    return top


def role_of (person, entry, roles, merges, addresses, writers=None):
    """{"role"} and, for a maintainer who merged a pull request, {"maintainerSince"} (see top_contributors)."""
    logins = {one_account (person['login']).lower ()} if person['login'] else set ()
    logins |= {login for login, value in roles.items () if person['login'] and one_account (login).lower () in logins}
    writers = writers or {}
    if any (writers[login] if login in writers else roles.get (login) in MAINTAINER_ASSOCIATIONS for login in logins):
        keys = {'github:' + login for login in logins} | {key for name in person['names'] for key in addresses.get (name, ())}
        months = [month for month, key in merges if key in keys]
        return {'role': 'maintainer', **({'maintainerSince': months[0]} if months else {})}
    return {'role': 'contributor' if person['commits'] > 0 or entry.get ('pulls') else 'member'}


def profile_of (found, since, scripts):
    """The profile keys of one person (see top_contributors) from what achievements found for each of
    their names (None for a name with nothing)."""
    found = [f for f in found if f]
    profile = {}
    if since:
        profile['since'] = since
    releases = set ().union (*(f['releases'] for f in found))
    if releases:
        profile['releases'] = len (releases)
    commands = {}
    for role in ('built', 'asked'):
        names = {name for f in found for name in f['commands'][role]}
        if names:
            areas = collections.Counter ()
            for f in found:
                for group, number in f['groups'][role].items ():
                    if group in AREA_OF_GROUP:
                        areas[AREA_OF_GROUP[group]] += number
            commands[role] = {'count': len (names), 'areas': [area for area, _ in
                                                              sorted (areas.items (), key=lambda a: (-a[1], a[0]))[:PROFILE_AREAS]]}
    if commands:
        profile['commands'] = commands
    components = {role: len ({name for f in found for name in f['components'][role]}) for role in ('built', 'asked')}
    components = {role: number for role, number in components.items () if number}
    if components:
        profile['components'] = components
    if scripts:
        profile['scripts'] = list (scripts)
    highlights = []
    for f in found:
        highlights += [line for line in f['highlights'] if line not in highlights]
    if highlights:
        profile['highlights'] = highlights[:PROFILE_HIGHLIGHTS]
    parts = collections.defaultdict (set)
    for f in found:
        for part, commits in f['parts'].items ():
            parts[part] |= commits
    parts = {part: len (commits) for part, commits in parts.items ()}
    written = sum (parts.values ())
    shown = [part for part, number in sorted (parts.items (), key=lambda a: (-a[1], a[0]))
             if number >= 3 and number * 20 >= written][:PROFILE_PARTS]
    if shown:
        profile['parts'] = shown
    written = set ().union (*(f['written'] for f in found)) if found else set ()
    assisted = set ().union (*(f['assisted'] for f in found)) if found else set ()
    if len (written) >= 3 and assisted:
        profile['assisted'] = round (100 * len (assisted) / len (written))
    merged = sum (f.get ('merged', 0) for f in found)
    if merged:
        largest = sorted ({pull for f in found for pull in f.get ('largest', [])}, key=lambda pull: (-pull[0], pull[1]))
        profile['pulls'] = {'count': merged, 'largest': [{'number': number, 'title': title}
                                                         for _, number, title in largest[:PROFILE_PULLS] if title]}
    return profile


# ---- Discord ----

def discord_token ():
    # Stripped: a token pasted into a secret often ends with a line break, which is not a valid
    # header value and would stop every Discord request.
    for name in ('DISCORD_STATS_TOKEN', 'DISCORD_BOT_TOKEN'):
        token = (os.environ.get (name) or '').strip ()
        if token:
            return token
    return ''


def discord_get (path, token=None):
    headers = {'Authorization': 'Bot ' + token} if token else {}
    data, _ = request_json (DISCORD_API + path, headers)
    return data


def read_invite (code):
    data = discord_get (f'/invites/{code}?with_counts=true')
    return data['guild']['id'], data.get ('approximate_member_count')


def read_members (guild, token):
    """(joined_at of every person still in the server, number of bots), or None without the intent."""
    joined, bots, after = [], 0, '0'
    while True:
        try:
            page = discord_get (f'/guilds/{guild}/members?limit=1000&after={after}', token)
        except urllib.error.HTTPError as error:
            if error.code in (401, 403):
                print ('Discord members not readable: enable the Server Members Intent of the bot.', file=sys.stderr)
                return None
            raise
        for member in page:
            if member['user'].get ('bot'):
                bots += 1
            elif member.get ('joined_at'):
                joined.append (member['joined_at'])
        if len (page) < 1000:
            return joined, bots
        after = page[-1]['user']['id']


def author_key (token, user_id):
    """A Discord user as the state keeps them: a hash of their id keyed with the bot token, which
    nobody without the token can turn back into the id."""
    return hmac.new (token.encode (), str (user_id).encode (), hashlib.sha256).hexdigest ()[:16]


def token_key (token):
    """A fingerprint of the token, to tell whether the stored author keys were made with it."""
    return author_key (token, 'tapir-community-state')


def newer (a, b):
    """The later of two Discord ids (snowflakes, which grow with time), either of which may be None."""
    if a is None or b is None:
        return a if b is None else b
    return a if int (a) >= int (b) else b


def by_person (token):
    """What read_messages keeps of a message by default: (created_at, author_key) of a message by a
    person, None (left out) of a bot's."""
    return lambda message: None if message['author'].get ('bot') else (message['timestamp'], author_key (token, message['author']['id']))


def read_history (channel_id, token, messages, seen, after=None, keep=None):
    """Adds what keep makes of each message of one channel or thread (by_person by default; a None
    is left out), only of those after the id `after` when given. Returns the newest message id read
    (or `after` when there was none), or False when the bot cannot read it."""
    keep = keep or by_person (token)
    newest = after
    cursor = f'&after={after}' if after else ''
    while True:
        try:
            page = discord_get (f'/channels/{channel_id}/messages?limit=100{cursor}', token)
        except urllib.error.HTTPError as error:
            if error.code in (401, 403):
                return False
            raise
        for message in page:
            newest = newer (newest, message['id'])
            if message['id'] not in seen:
                seen.add (message['id'])
                item = keep (message)
                if item is not None:
                    messages.append (item)
        if len (page) < 100:
            return newest
        # With after, Discord gives the 100 messages that follow it; without, the 100 before.
        cursor = f'&after={max (page, key=lambda m: int (m["id"]))["id"]}' if after \
            else f'&before={min (page, key=lambda m: int (m["id"]))["id"]}'


def archived_threads (channel_id, token, newer_than=None):
    """The archived public threads of a text, announcement or forum channel, newest archived first;
    with newer_than (an aware datetime), only those archived since then."""
    threads, before = [], ''
    while True:
        try:
            page = discord_get (f'/channels/{channel_id}/threads/archived/public?limit=100{before}', token)
        except urllib.error.HTTPError as error:
            if error.code in (401, 403):
                return threads
            raise
        found = page.get ('threads', [])
        if newer_than is not None:
            kept = [t for t in found if datetime.datetime.fromisoformat (
                t['thread_metadata']['archive_timestamp'].replace ('Z', '+00:00')) >= newer_than]
            threads += kept
            if len (kept) < len (found):
                return threads
        else:
            threads += found
        if not page.get ('has_more') or not found:
            return threads
        before = '&before=' + found[-1]['thread_metadata']['archive_timestamp']


def read_messages (guild, token, newest=None, archived_since=None, keep=None):
    """(messages, newest): what keep makes of every message the bot can read (text and announcement
    channels, and the threads of those and of forum channels (posts), active and archived), each
    once; by default (created_at, author_key) of every message by a person (see read_history);
    and {channel or thread id: newest message id read}.

    With the previous run's newest, only what is new is read: a channel or thread whose last
    message is no newer than the one read last time is skipped without a request, and the others
    are read from that message on; and only the threads archived since archived_since are listed,
    as a thread that got a message since the last run was active then or was archived after it."""
    newest = dict (newest or {})
    channels = [c for c in discord_get (f'/guilds/{guild}/channels', token) if c.get ('type') in (0, 5, 15)]
    threads = {t['id']: t for t in discord_get (f'/guilds/{guild}/threads/active', token).get ('threads', [])}
    messages, seen, skipped = [], set (), 0

    def read (place):
        last, known = place.get ('last_message_id'), newest.get (place['id'])
        if known and (not last or int (last) <= int (known)):
            return True
        result = read_history (place['id'], token, messages, seen, after=known, keep=keep)
        if result is False:
            return False
        if result:
            newest[place['id']] = result
        return True

    for channel in channels:
        if channel['type'] != 15 and not read (channel):  # a forum has only threads
            skipped += 1
            continue
        for thread in archived_threads (channel['id'], token, archived_since if newest else None):
            threads.setdefault (thread['id'], thread)
    for thread in threads.values ():
        if not read (thread):
            skipped += 1
    if skipped:
        print (f'{skipped} Discord channels or threads are not readable by the bot and were left out.', file=sys.stderr)
    return messages, newest


# ---- the state of the last run ----

STATE_VERSION = 2   # 2: items carry their author's association, so the first run reads everything again
# A run reads everything again when the last full read is older than this, so what reading only
# what changed cannot see (a deleted message or issue, a comment edited to a test result, an
# address linked to an account later) is put right within a month.
FULL_READ_DAYS = 28
# A run reads again what changed from this long before the last run started, so nothing that
# changed while that run was reading is lost.
OVERLAP = datetime.timedelta (days=1)
# Discord authors are kept this long after their last message, for the participants of a year.
AUTHOR_DAYS = 400


def parse_time (text):
    return datetime.datetime.fromisoformat (text.replace ('Z', '+00:00'))


def read_state (path, full=False):
    """The previous run's community-state.json, or {} when there is none, it cannot be read or it
    is of another version (or full asks to read everything again)."""
    if full or not path or not os.path.exists (path):
        return {}
    try:
        with open (path, encoding='utf-8') as file:
            state = json.load (file)
    except (OSError, ValueError):
        return {}
    return state if isinstance (state, dict) and state.get ('version') == STATE_VERSION else {}


def part (state, name, stamp, check):
    """One part of the state ("github", "discord"), or {} for a full read of it: when it is missing,
    lacks what check needs, or its last full read is older than FULL_READ_DAYS. Each part keeps
    "readAt", when the last run that read it without an error started, and "fullAt", when the last
    full read of it started."""
    value = state.get (name)
    try:
        if not isinstance (value, dict) or not check (value):
            return {}
        parse_time (value['readAt'])
        return value if stamp - parse_time (value['fullAt']) <= datetime.timedelta (days=FULL_READ_DAYS) else {}
    except (KeyError, TypeError, ValueError, AttributeError):
        return {}


def since_of (previous):
    """When to read again from, for a part of the state: OVERLAP before its last read, or None."""
    return (parse_time (previous['readAt']) - OVERLAP).strftime ('%Y-%m-%dT%H:%M:%SZ') if previous else None


def stamped (previous, stamp, values, complete=True):
    """A part of the new state: values, with the times. A read that did not complete keeps the
    previous readAt, so what it missed is read again next time; without a previous one, the part
    is left out, so the next run reads all of it again."""
    time = stamp.strftime ('%Y-%m-%dT%H:%M:%SZ')
    if not complete and not previous:
        return None
    return dict (values, readAt=time if complete else previous['readAt'], fullAt=previous['fullAt'] if previous else time)


# ---- assembling ----

def month_range (first, last):
    year, month = int (first[:4]), int (first[5:7])
    while f'{year:04d}-{month:02d}' <= last:
        yield f'{year:04d}-{month:02d}'
        month += 1
        if month > 12:
            year, month = year + 1, 1


def members_change (history, today, members):
    """The change against the stored count closest to 30 days before today, at least a day old."""
    today_date = datetime.date.fromisoformat (today)
    older = [h for h in history if (today_date - datetime.date.fromisoformat (h['date'])).days >= 1]
    if not older:
        return None
    target = [h for h in older if (today_date - datetime.date.fromisoformat (h['date'])).days >= 30]
    base = target[-1] if target else older[0]
    return {'diff': members - base['members'], 'days': (today_date - datetime.date.fromisoformat (base['date'])).days}


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--repo', required=True)
    parser.add_argument ('--previous', help='the previous community.json, for the member history')
    parser.add_argument ('--state', help='the previous community-state.json, to read only what changed since')
    parser.add_argument ('--state-out', help='where to write this run\'s community-state.json')
    parser.add_argument ('--full', action='store_true', help='read everything again, whatever the state says')
    parser.add_argument ('--out', required=True)
    args = parser.parse_args ()

    stamp = now ()
    today = stamp.date ().isoformat ()
    current_month = today[:7]
    year_ago = (stamp - datetime.timedelta (days=365)).isoformat ()
    series = collections.defaultdict (collections.Counter)
    totals, people = {}, set ()

    state = read_state (args.state, args.full)
    new_state = {'version': STATE_VERSION}

    commits, credits, addresses, samples, credited = read_commits ()
    try:
        pulls = pull_requests ()
        brought = achievements (credited, pulls)
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        print (f'What the contributors brought not read: {error}', file=sys.stderr)
        pulls, brought = None, {}
    scripts = marketplace_authors ()
    for date, author in commits:
        series['commits'][month_of (date)] += 1
    for date, name in credits:
        if date >= year_ago:
            people.add ('git:' + name.lower ())
    totals['commits'] = len (commits)
    top = top_contributors (credits, addresses, {}, {}, {}, brought=brought, scripts=scripts)

    github = part (state, 'github', stamp, lambda g: isinstance (g['items'], dict) and isinstance (g['tests'], dict)
                   and isinstance (g['logins'], dict))
    print (f'GitHub: reading what changed since {since_of (github)}' if github else 'GitHub: reading everything')
    try:
        items = read_items (args.repo, github.get ('items'), since_of (github))
    except (urllib.error.URLError, KeyError, ValueError) as error:
        print (f'GitHub issues and pull requests not read: {error}', file=sys.stderr)
        # The previous run's items still count, a day old, and are read again next time.
        items = github.get ('items')
        if github:
            new_state['github'] = github
    if items is not None:
        complete = 'github' not in new_state
        opened, merged, pull_authors, reports = read_github (items)
        for date, _ in opened:
            series['issuesOpened'][month_of (date)] += 1
        for date in merged:
            series['pullRequestsMerged'][month_of (date)] += 1
        for date, login in opened + pull_authors:
            if date >= year_ago and not BOT_NAME.search (login):
                people.add ('github:' + one_account (login).lower ())
        # Without the tests or the logins the reports still count: a person is then matched by name.
        try:
            tested = count_tests (args.repo, github.get ('tests'), since_of (github))
        except (urllib.error.URLError, KeyError, ValueError) as error:
            print (f'Test results not read: {error}', file=sys.stderr)
            tested, complete = github.get ('tests') or {}, False
        try:
            logins, answers = commit_logins (args.repo, samples, github.get ('logins'))
        except (urllib.error.URLError, KeyError, ValueError) as error:
            print (f'Commit accounts not read: {error}', file=sys.stderr)
            answers, complete = github.get ('logins') or {}, False
            logins = {key: answers[address_digest (key)] for key in samples if answers.get (address_digest (key))}
        if pulls is not None:
            # Now that the authors of the pull requests are known, what each one brought is theirs.
            try:
                brought = achievements (credited, pulls, {int (number): i['login'] for number, i in items.items ()
                                                          if i.get ('merged') and i.get ('login')})
            except (OSError, subprocess.CalledProcessError, ValueError) as error:
                print (f'What the pull requests brought not read: {error}', file=sys.stderr)
        try:
            merges = pull_merges ()
        except (OSError, subprocess.CalledProcessError) as error:
            print (f'Merges not read: {error}', file=sys.stderr)
            merges = []
        tests = {login: len (n) for login, n in tested.items ()}
        top = top_contributors (credits, addresses, logins, reports, tests, brought=brought, scripts=scripts,
                                roles=associations (items), merges=merges)
        # Who of them may merge, from the repository's permissions (a few calls, one per person listed).
        writers = write_access (args.repo, [t.get ('login') for t in top])
        top = top_contributors (credits, addresses, logins, reports, tests, brought=brought, scripts=scripts,
                                roles=associations (items), merges=merges, writers=writers)
        if 'github' not in new_state:
            values = stamped (github, stamp, {'items': items, 'tests': tested, 'logins': answers}, complete)
            if values:
                new_state['github'] = values

    history = []
    if args.previous and os.path.exists (args.previous):
        try:
            with open (args.previous, encoding='utf-8') as file:
                history = [h for h in json.load (file).get ('memberHistory', [])
                           if isinstance (h, dict) and isinstance (h.get ('members'), int) and isinstance (h.get ('date'), str)]
        except (ValueError, AttributeError):
            history = []

    token = discord_token ()
    members_now = None
    guild = None
    discord = {}
    try:
        if token:
            # The server the bot is in, so a changed or expired invite never stops the counts.
            guilds = discord_get ('/users/@me/guilds', token)
            wanted = os.environ.get ('DISCORD_GUILD_ID') or ''
            guild = next ((g['id'] for g in guilds if g['id'] == wanted), guilds[0]['id'] if len (guilds) == 1 else None)
            if guild is None:
                print ('The bot is in several Discord servers: set DISCORD_GUILD_ID.', file=sys.stderr)
        if guild is None:
            guild, members_now = read_invite (os.environ.get ('DISCORD_INVITE') or DEFAULT_INVITE)
            if token:
                print ('No Discord bot token for the server: only the member count from the invite is read.', file=sys.stderr)
                token = ''
        if token:
            # The previous run's counts, when they were made in this server with this token.
            discord = part (state, 'discord', stamp, lambda d: d['guild'] == guild and d['key'] == token_key (token)
                            and isinstance (d['months'], dict) and isinstance (d['newest'], dict)
                            and isinstance (d['authors'], dict))
            print (f'Discord: reading what is new since {since_of (discord)}' if discord else 'Discord: reading everything')
            result = read_members (guild, token)
            if result is not None:
                joined, _ = result
                members_now = len (joined)
                for date in joined:
                    series['discordMembers'][month_of (date)] += 1  # joins; made cumulative below
            else:
                _, members_now = read_invite (os.environ.get ('DISCORD_INVITE') or DEFAULT_INVITE)
            messages, newest = read_messages (guild, token, discord.get ('newest'),
                                              parse_time (since_of (discord)) if discord else None)
            months = collections.Counter (discord.get ('months') or {})
            authors = dict (discord.get ('authors') or {})
            for date, author in messages:
                months[month_of (date)] += 1
                authors[author] = max (date[:10], authors.get (author, '')[:10])  # the day only
            cutoff = (stamp - datetime.timedelta (days=AUTHOR_DAYS)).date ().isoformat ()
            new_state['discord'] = stamped (discord, stamp, {
                'guild': guild, 'key': token_key (token), 'months': dict (sorted (months.items ())),
                'newest': newest, 'authors': {a: d for a, d in sorted (authors.items ()) if d >= cutoff}})
        else:
            print ('No Discord bot token: only the member count from the invite is read.', file=sys.stderr)
    except (urllib.error.URLError, KeyError, ValueError, IndexError) as error:
        print (f'Discord not read with the bot: {error}', file=sys.stderr)
        # The previous run's counts still count, a day old, and what is new is read next time.
        if discord:
            new_state['discord'] = discord
        if members_now is None:
            # The public invite still gives the member count when the bot cannot be used.
            try:
                _, members_now = read_invite (os.environ.get ('DISCORD_INVITE') or DEFAULT_INVITE)
            except (urllib.error.URLError, KeyError, ValueError) as invite_error:
                print (f'Discord invite not read either: {invite_error}', file=sys.stderr)
    counted = new_state.get ('discord')
    if counted and sum (counted['months'].values ()):
        series['discordMessages'].update (counted['months'])
        totals['discordMessages'] = sum (counted['months'].values ())
        people.update ('discord:' + a for a, d in counted['authors'].items () if d[:10] >= year_ago[:10])

    if isinstance (members_now, int):
        totals['discordMembers'] = members_now
        change = members_change (history, today, members_now)
        if change:
            totals['discordMembersChange'] = change
        history = [h for h in history if h['date'] != today] + [{'date': today, 'members': members_now}]
        cutoff = (stamp.date () - datetime.timedelta (days=HISTORY_DAYS)).isoformat ()
        history = sorted ((h for h in history if h['date'] >= cutoff), key=lambda h: h['date'])
    if people:
        totals['participants'] = len (people)

    # Months from the first one with any count to the last finished one, every series in each.
    known = sorted (m for counter in series.values () for m in counter if m < current_month)
    months = []
    if known:
        running = sum (count for month, count in series.get ('discordMembers', {}).items () if month < known[0])
        for month in month_range (known[0], max (known)):
            entry = {'month': month}
            for key, counter in series.items ():
                if key == 'discordMembers':
                    running += counter.get (month, 0)
                    entry[key] = running
                else:
                    entry[key] = counter.get (month, 0)
            months.append (entry)

    data = {
        'version': 1,
        'generatedAt': stamp.strftime ('%Y-%m-%dT%H:%M:%SZ'),
        'months': months,
        'totals': totals,
        'topContributors': top,
        'memberHistory': history,
    }
    os.makedirs (os.path.dirname (args.out) or '.', exist_ok=True)
    with open (args.out, 'w', encoding='utf-8') as file:
        json.dump (data, file, indent=1, ensure_ascii=False)
        file.write ('\n')
    if args.state_out:
        os.makedirs (os.path.dirname (args.state_out) or '.', exist_ok=True)
        with open (args.state_out, 'w', encoding='utf-8') as file:
            json.dump (new_state, file, separators=(',', ':'), ensure_ascii=False)
            file.write ('\n')
    print (f'{len (months)} months ({months[0]["month"] if months else "-"} to {months[-1]["month"] if months else "-"}), '
           f'series: {", ".join (sorted (series))}; totals: {json.dumps (totals)}')


if __name__ == '__main__':
    main ()
