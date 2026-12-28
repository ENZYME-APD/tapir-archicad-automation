# Tapir Discord issue bot

Watches the project's Discord channels for messages that read like a **bug
report** or a **feature request**, files each one as a GitHub issue in this
repository, and replies to the Discord message with the number and link of
the created issue.

It runs as a GitHub Actions workflow
([`.github/workflows/discord_issue_bot.yml`](../../.github/workflows/discord_issue_bot.yml)),
so no server hosting is needed. It is scheduled at :13 and :43 of every hour;
GitHub skips some scheduled runs when it is busy, which delays an issue but loses
nothing, because each run scans the last day. Every run:

1. Fetches the recent messages (default: last 24 hours) of each configured
   channel over the Discord REST API.
2. Asks Claude whether each message is an actionable Tapir bug report or
   feature request. Casual chat, questions and help requests are ignored,
   unless the question points at something concrete that Tapir lacks or
   gets wrong ("command X does not support Y, how should I handle that?").
   Classification runs through the Claude Code CLI on a Pro/Max
   subscription, authorized by `CLAUDE_CODE_OAUTH_TOKEN` — the same
   credential the repository's other Claude workflows use. No Anthropic
   API key is needed.
3. Creates a GitHub issue labelled `bug` or `enhancement` plus `discord`,
   containing a summary, the quoted original message and a link back to it.
4. Adds a ✅ reaction to the Discord message (this is how the bot remembers it
   has already handled a message) and replies to it with the issue number.
5. Moves its 👀 reaction to the last message it checked. Each channel
   carries only one 👀: the next run continues with the messages after it,
   so messages classified as *not* actionable are not classified again.
   When a message has to wait for the next run (the issue limit was
   reached, or the duplicate search or filing it failed), the scan of that
   channel stops there and the next run continues from it. A message the
   classifier cannot answer for is skipped once the classifier answers for
   the next one, and listed on the borderline issue below; when the next
   one fails too, the classifier is down and the scan stops there as well.
   Actionable-looking messages that fall just short of the confidence
   threshold count as checked too, but are recorded on a rolling
   **Borderline Discord reports** issue (and in the workflow run's
   summary) so a maintainer can file them by hand if the classifier was
   too cautious. Closing that issue archives it; the bot opens a fresh
   one when needed. Only calls with confidence 0.5 or higher are
   recorded there — an actionable call below 0.5 leaves just a log line.

Consecutive messages of one author are read together as one report: they
are classified together, filed as one issue quoting all of them, and the
reply and ✅ go to the first of them. The newest such run is left for the
next scan while its last message is less than 10 minutes old, as its
author may still be typing.

Messages that are not classified at all — shorter than
`MIN_MESSAGE_LENGTH`, an attachment without text — count as checked too,
so the 👀 moves past them. Bot and system messages are not classified and
do not carry the 👀. The run log lists, for every channel, how many
messages follow the 👀, and for each of them what happened, including why
one was skipped or left for the next run.

## The share channel

A channel named `share-a-script` (or listed in `DISCORD_SHARE_CHANNEL_IDS`,
which is also scanned) is for sharing scripts and asking for them. A script is
filed without the classifier. A message with a `.py` attachment (up to four files, together
under 48,000 characters) or a fenced code block of five lines or more:

1. becomes a GitHub issue labelled `script-share` and `discord` holding the
   author's words, quoted, and every file exactly as sent, in a code block
   with the Discord jump link and the usual `discord-message-id` marker;
2. gets a reply with the issue link, saying the script will be adapted and
   that the author is asked to confirm it, and that shared scripts are
   published under the MIT licence unless the author says otherwise;
3. is then prepared by the issue bot, which turns the issue into one pull
   request adding `marketplace/<slug>/` (see `CLAUDE.md`, "Script
   marketplace").

Every other message in the channel is classified like a message of any watched
channel: a request for a new script ("Could the bot make a script that ...")
is a feature request, filed as an `enhancement` issue, which the issue bot
writes into `marketplace/` (see `CLAUDE.md`, "Script marketplace"); chat is
only checked off, and an image without text is not classified. A file that
is too large, not UTF-8 text, or not `.py` is not shared; a download that fails
stops the scan of the channel at that message, which the next run reads
again with a fresh attachment link (a script that keeps failing holds the
channel only until it is older than `LOOKBACK_MINUTES`). The bot creates the `script-share` label if the
repository does not have it, because an issue created with a missing label
loses it silently and would never be prepared.

Attachments are fetched only from Discord's CDN (`cdn.discordapp.com`,
`media.discordapp.net`), without the bot token, and are never run. A marker
line inside a shared script is broken with a zero-width space so that it
cannot make the duplicate check skip another report; the script is otherwise
unchanged. The channel is found by its name; set `SHARE_CHANNEL_NAME` if it
is called something else, or `DISCORD_SHARE_CHANNEL_IDS` (a repository
variable) to name it by ID.

Duplicates are prevented twice over: a message carrying the bot's own ✅
reaction is skipped, and before creating an issue the bot searches
existing issues for the Discord message ID (which is embedded in every
issue body).

Earlier versions put a 👀 on every message classified as not actionable.
Run the workflow by hand with **cleanup seen marks** checked to remove
those from each channel's whole history, keeping only the newest one as the
checkpoint; regular runs also remove them from the messages they scan.

Only regular channel messages are scanned — threads and forum posts are
not read, so reports posted there will not become issues. Screenshots
are not analyzed either: a message with an attachment is classified by
its caption alone (a short caption is fine — an attachment exempts it
from the minimum message length), and a caption-less image is skipped
entirely.

Messages older than the lookback window are never revisited. Note that
GitHub disables scheduled workflows after 60 days without repository
activity; if the schedule was ever paused for longer than a day,
re-enable it and run the workflow once manually with the *lookback
minutes* input raised to cover the gap.

Because the issues are created with the workflow's own `GITHUB_TOKEN`,
opening them starts no other workflow. So after each run that created
issues, a second job (`triage`, the only one holding the `actions: write`
permission) dispatches the Claude issue bot (`claude_issue_triage.yml`) for
each of them: it answers the issue and, where it can, opens a fix as a
draft pull request, as for any issue a person opens. If a dispatch fails,
a comment on the issue or the `claude-fix` label still starts it. To start
it for issues filed earlier, run the workflow by hand with *dry run*
checked and their numbers in *triage issues*.

## Starting a scan from Discord

`/triage` in the Discord server starts this workflow at once (options `dry_run`
and `lookback_minutes`), for the people allowed to use it, which helps when
GitHub drops scheduled runs. It is a separate small Worker, not part of this
workflow: see [triage-command/](triage-command/README.md).

## Filing one message from Discord

**File as issue** in a message's Apps menu (right-click the message, or its
*...* menu, then *Apps*) files that message straight away, for the same
people. The Worker starts this workflow with `picked_channel_id`,
`picked_message_id` and `picked_by`, and the script (`PICKED_*` variables)
handles only that message:

- It is filed whatever the classifier thinks of it and however short it is,
  as a person decided; the classifier only writes the title, summary and
  type (bug or feature). The issue says who picked it.
- Only a message of a person is filed, and only in a channel the scan
  watches or a public thread of one: its text goes into a public issue, so a
  message in a staff-only channel or a private thread is refused. In the share
  channel (or a thread of it) a message with a script is filed as a
  `script-share` issue, and any other message as in every channel.
- A message filed before (its ✅, or an issue with its ID) is not filed again.
- The 👀 checkpoint stays where it is, and the daily cap does not apply: it
  is one message a person chose. The scheduled scan skips it by its ✅.
- Its run has a concurrency group of its own, so a scan waiting behind
  another cannot cancel it.

It files only the message picked, not the author's messages after it, which
the scheduled scan reads together as one report.

## One-time setup

### 1. Create the Discord bot

1. In the [Discord developer portal](https://discord.com/developers/applications),
   create an application and add a **Bot** to it.
2. Under *Bot*, enable the **Message Content Intent** (without it the API
   returns messages with empty text; the bot fails the run when every
   recent human message comes back empty, so the mistake cannot stay
   silent).
3. Copy the **bot token**.
4. Invite the bot to the server via *OAuth2 → URL Generator*: scope `bot`,
   permissions **View Channels**, **Read Message History**, **Send Messages**
   and **Add Reactions**.
5. Collect the IDs of the channels to watch: enable *Developer Mode* in your
   Discord settings, then right-click a channel → *Copy Channel ID*.

### 2. Configure the repository

Under *Settings → Secrets and variables → Actions* add:

| Kind     | Name                      | Value                                    |
| -------- | ------------------------- | ---------------------------------------- |
| Secret   | `DISCORD_BOT_TOKEN`       | the bot token from step 1                |
| Secret   | `CLAUDE_CODE_OAUTH_TOKEN` | Claude Code OAuth token (run `claude setup-token` locally) — classification then draws on the Pro/Max subscription, like the repo's other Claude workflows |
| Variable | `DISCORD_CHANNEL_IDS`     | comma-separated channel IDs to watch     |

Also create a **`discord` label** in the repository (*Issues → Labels*):
the bot tags every issue it files with it, next to `bug` or `enhancement`.
A missing label is dropped from the issue rather than failing the run,
so this step is recommended, not required — but the label also drives
the daily issue cap (see Tuning), which only counts labelled issues.

The workflow uses the built-in `GITHUB_TOKEN` to create issues and to
start the issue triage for them; no extra GitHub credential is needed. While none of the values above are configured,
the scheduled run exits without doing anything, so enabling the workflow
before finishing the setup is harmless (a *partially* configured bot fails
loudly instead, so a renamed secret cannot go unnoticed).

### 3. Try it

Run the workflow by hand from the *Actions* tab (*Discord Issue Bot → Run
workflow*) with **dry run** checked: the log shows how each recent message
was classified, without creating issues or posting to Discord. When the
result looks right, run it again without dry run, or just wait for the
schedule.

After the first real issue appears, verify the duplicate backstop once:
search the repository's issues for `discord-message-id:` and confirm the
new issue is found. The ✅ reaction is the primary duplicate guard; the
search is the fallback for a lost reaction, and it relies on GitHub
indexing the marker line in the issue body.

## Tuning

All knobs are environment variables of the script
([`discord_issue_bot.py`](discord_issue_bot.py)); the workflow sets the
important ones and the rest fall back to defaults:

| Variable             | Default         | Meaning                                          |
| -------------------- | --------------- | ------------------------------------------------ |
| `CLAUDE_MODEL`       | (CLI default)   | model used to classify messages; defaults to the Claude Code CLI's own default model |
| `LOOKBACK_MINUTES`   | `1440`          | how far back each run scans; the wide overlap is nearly free because messages up to the 👀 checkpoint are skipped without a model call |
| `MAX_ISSUES_PER_RUN` | `5`             | safety cap on issues created per run             |
| `MAX_ISSUES_PER_DAY` | `20`            | backstop across runs: when this many `discord`-labelled issues were created in the last 24 h, a run creates none (`0` disables) |
| `MIN_CONFIDENCE`     | `0.7`           | classifier confidence required to file an issue  |
| `MIN_MESSAGE_LENGTH` | `25`            | messages shorter than this are never considered  |
| `DRY_RUN`            | `false`         | classify and log only, no issues/replies         |
| `DISCORD_SHARE_CHANNEL_IDS` | (none)   | comma-separated IDs of share channels, scanned in addition to `DISCORD_CHANNEL_IDS` (see The share channel) |
| `SHARE_CHANNEL_NAME` | `share-a-script` | name of the channel where scripts are shared (and requested) |
| `CLEANUP_SEEN_MARKS` | `false`         | only remove the bot's 👀 from every message except the newest per channel, then exit |
| `PICKED_CHANNEL_ID`, `PICKED_MESSAGE_ID` | (none) | set together: file only this message, picked with *File as issue* (see Filing one message from Discord); the workflow's `picked_*` inputs |
| `PICKED_BY`          | (none)          | who picked it, named in the issue                |

Running it locally works too:

```bash
pip install -r tools/discord-issue-bot/requirements.txt
export DISCORD_BOT_TOKEN=... DISCORD_CHANNEL_IDS=... \
       GITHUB_TOKEN=... GITHUB_REPOSITORY=ENZYME-APD/tapir-archicad-automation \
       CLAUDE_CODE_OAUTH_TOKEN=... DRY_RUN=true
python tools/discord-issue-bot/discord_issue_bot.py
```

The offline unit tests (no Discord, GitHub or Claude access needed) run
with:

```bash
cd tools/discord-issue-bot && python -m unittest test_discord_issue_bot
```
