# The `/triage` and *File as issue* commands

Type `/triage` in the Tapir Discord server and the Discord issue bot scans the
channels right away, instead of waiting for the next scheduled run (GitHub
drops many of those when it is busy). Options: `dry_run` (log only, no issues)
and `lookback_minutes` (1 to 10080; empty keeps the bot's default of one day).

Right-click a message (or open its *...* menu), then **Apps → File as issue**,
and the bot files that message as an issue at once and replies to it with the
link, whatever its classifier would have said: a person decided. The same
people may use it as `/triage`. What the workflow does with it:
[../README.md](../README.md#filing-one-message-from-discord).

Discord sends a command to an HTTPS address, and GitHub Actions cannot
listen on one, so this folder holds the small piece that does: a Cloudflare
Worker ([`worker.js`](worker.js), free tier, no dependencies). It

1. checks that the request really comes from Discord (Ed25519 signature, at
   most five minutes old);
2. checks that the person may run it: a role in `ALLOWED_ROLE_IDS` or a user in
   `ALLOWED_USER_IDS`. **With neither set nobody is allowed.** It also refuses
   other servers when `DISCORD_GUILD_ID` is set;
3. starts the **Discord Issue Bot** workflow with `workflow_dispatch`
   (`dry_run`, `lookback_minutes` for `/triage`; `picked_channel_id`,
   `picked_message_id` and `picked_by` for *File as issue*, after checking that
   the IDs are Discord IDs and the message is not a bot's), then tells the
   person, in a reply only they see, whether it started.

It never reads messages, never creates issues and never holds the Discord bot
token. The scan itself, its duplicate guards, its daily issue cap and its
checkpoint are the workflow's, unchanged; its `concurrency` group queues a scan
started while another runs, so pressing the command twice cannot overlap.

A plain @mention of the bot is not possible this way: Discord sends mentions
only over a connection that stays open, which a Worker (or GitHub Actions)
cannot hold. *File as issue* is the way to point the bot at a message.

## One-time setup

You need a Cloudflare account (free) and someone with write access to the
repository for the GitHub token.

1. **Discord application.** In the
   [developer portal](https://discord.com/developers/applications) open the
   bot's application, *General Information*, and copy the **Application ID**
   and the **Public Key**.
2. **GitHub token.** *Settings → Developer settings → Fine-grained tokens*:
   resource owner `ENZYME-APD`, **only** the repository
   `tapir-archicad-automation`, repository permission **Actions: Read and
   write** and nothing else. Give it an expiry and note the date to renew it.
3. **IDs.** In Discord enable *Developer Mode*, then copy the server's ID and
   the role (or user) IDs that may use `/triage`. Put them in the `[vars]` of
   [`wrangler.toml`](wrangler.toml) (they are not secrets; a deploy overwrites
   values set only in the dashboard).
4. **Deploy.**

   ```bash
   cd tools/discord-issue-bot/triage-command
   npx wrangler deploy
   npx wrangler secret put DISCORD_PUBLIC_KEY   # the Public Key from step 1
   npx wrangler secret put GITHUB_TOKEN         # the token from step 2
   ```

   Wrangler prints the Worker's address (`https://tapir-discord-triage.<you>.workers.dev`).
5. **Tell Discord the address.** In the developer portal, *General
   Information → Interactions Endpoint URL*: paste it and save. Discord sends a
   signed test request and only saves the address if the Worker answers it
   correctly, which proves the public key is right.
6. **Register the commands** (the bot's own token, the same as the
   `DISCORD_BOT_TOKEN` secret; it registers `/triage` and *File as issue*
   together, and replaces any other command of the bot on the server):

   ```bash
   DISCORD_BOT_TOKEN=... python register_command.py --application-id <id> --guild-id <server id>
   ```

   Both start out visible only to people with the *Manage Server*
   permission. To open them to the allowed role, use *Server Settings →
   Integrations → the bot → /triage* and *File as issue*. The Worker checks the
   roles itself in any case, so opening them in Discord does not let anyone
   else through.

   A Worker set up before *File as issue* existed needs only `npx wrangler
   deploy` in this folder and this step again; nothing else changes.
7. **Invite scope.** If the bot was invited with the `bot` scope only, invite
   it once more with the `applications.commands` scope added (*OAuth2 → URL
   Generator*); otherwise Discord does not show the command.

## The hourly downloads count

The same Worker has a Cron Trigger (`[triggers]` in [`wrangler.toml`](wrangler.toml),
minute 41 of every hour, UTC) that starts `site_data.yml` with `downloads_only`:
the hourly count of the release downloads that the website's Downloads page
starts from. GitHub's own schedules are dropped or hours late when GitHub is
busy (on 6 Dec 2026 the hourly one did not run once in seven hours); a
dispatch is not. The workflow keeps its hourly schedule as a fallback, so a
missed or doubled run does no harm.

It uses the same `GITHUB_TOKEN` (Actions: Read and write) and needs nothing
new but a deploy after the change: `npx wrangler deploy` in this folder.
`SITE_DATA_WORKFLOW = ""` in `[vars]` turns it off. A refused dispatch is
written to the Worker's log (*Workers → tapir-discord-triage → Logs*).

## Tests

Offline, no Discord, GitHub or Cloudflare access needed (the workflow runs them
on every scan):

```bash
cd tools/discord-issue-bot/triage-command
node --test worker.test.js && python -m unittest test_register_command
```

They cover the signature check (valid, tampered, wrong key, stale), the
allowed-role/user logic including failing closed, the dispatch requests of both
commands, the checks on the picked message, the hourly downloads count, the
option limits and the failure messages. They do **not** run against the real
Discord, GitHub or Cloudflare; the setup above is the first time those meet.

## Changing it

If a command or its options change, change `register_command.py`, `parseOptions`
or `parsePickedMessage` in `worker.js` and the tests together, then register
again. *File as issue* is matched by its name: renaming it means changing
`FILE_AS_ISSUE` in `worker.js` too (a test checks the two agree). Renew the GitHub token
before it expires (a Worker with an expired token answers "GitHub refused the
token").
