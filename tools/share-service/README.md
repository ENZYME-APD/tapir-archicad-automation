# The share service

*Tapir > Share a Script...* in Archicad sends a script here. This small
[Cloudflare Worker](worker.js) (free plan, no dependencies) turns it into a public GitHub issue
labelled `script-share`. The issue bot adapts that issue into a marketplace pull request, as it does
for scripts shared on Discord (CLAUDE.md, "Script marketplace"). *Tapir > My Shared Scripts...* asks
the service for each share's status, sends the person's answers to the bot's questions and their
confirmation of the adapted script.

## What it collects: nothing

- **What the person gives:** the script and, if they want, the name it is credited under: a name,
  or `@` and a GitHub username (credited as that user; a name without `@` is never looked up, so a
  stranger whose login happens to match is not pinged or credited). Left empty, the script is listed as shared
  anonymously, under Tapir. Both go into the public issue, as the dialog says.
- **Confidential content:** the script is posted as it was sent, before it is adapted, so the
  dialog says so and keeps Share off until the person confirms the file holds nothing confidential
  (client, project and office names, trademarks, internal paths and codes) and may be published
  under the MIT licence. The issue tells the issue bot to leave out whatever was missed, by
  [the marketplace rules](../../marketplace/README.md#confidential-always-removed-never-repeated),
  without repeating it in the pull request or its comments (`CONFIDENTIAL_RULE` in `worker.js`).
- **The sharing terms:** the same checkbox is the agreement to the
  [sharing terms](https://archicad-api.com/scripts/share/terms/) (`docs/scripts/share/terms/`), which the
  dialog's *Read the Terms* button opens. The add-on sends the version it showed as `termsVersion`, the
  issue records it, and a request without one, or with a version outside `MIN_TERMS_VERSION` to
  `TERMS_VERSION`, is refused before anything is posted. To change the terms, raise their version on the
  page, `TERMS_VERSION` in `worker.js` and `SharingTermsVersion` in `ShareDialog.cpp` together; raise
  `MIN_TERMS_VERSION` too when people must agree to the new version before sharing again.
- **What the add-on adds:** the Tapir, Archicad and OS versions, which help the bot adapt the
  script. The released add-on also sends an email field; it is never used or written anywhere.
- **No address, no log:**
  - The Worker reads no request header but `User-Agent` and `Content-Length`, so it never sees the
    sender's IP address (a test checks this).
  - It logs nothing: `wrangler.toml` turns observability and logs off.
  - Cloudflare, like any web host, handles the connection to deliver the request; the service
    keeps nothing of it.
- **No state:** a share's id is its issue number, and its key is an HMAC of that number with
  `SHARE_KEY_SECRET`, so the service stores nothing about a share. Only the add-on that shared a
  script has its key, in the person's own `Documents/Tapir/config.json`.
- **One count a day:** the daily cap keeps a single number per day (`shares-<date>`, deleted after
  two days) in a KV namespace, with no identifier in it.

## What it answers

The add-on's side is `archicad-addon/Sources/ShareDialog.cpp`.

| Request | Answer |
| --- | --- |
| `POST /share` `{"version": 1, "file": {"name", "content"}, "creditName"?, "summary"?, "archicadVersion"?, "tapirVersion"?, "os"?}` | `{"issueUrl", "shareId", "key"}`, after creating the issue |
| `GET /share/<id>?key=<key>` | `{"status": "waiting\|questions\|accepted\|declined", "questions": [...], "listingUrl"}` |
| `POST /share/<id>/reply?key=<key>` `{"text"}` | `{"ok": true}`, after posting the answer as a comment |
| `POST /share/<id>/confirm?key=<key>` | `{"ok": true}`, after posting the confirmation as a comment |

The status is read from the issue:
- **declined:** closed as not planned, or closed without a merged pull request;
- **accepted:** a pull request that closes it (`Fixes #<id>`) is open or merged; once merged,
  `listingUrl` is the script's page on archicad-api.com;
- **questions:** the issue bot's comment is the newest;
- **waiting:** anything else.

Every refusal is a 4xx or 5xx answer, and the add-on then opens the website's
[Share page](https://archicad-api.com/scripts/share/) instead.

**Limits:**
- requests whose `User-Agent` starts with `Tapir-Archicad-AddOn/`;
- a `.py` file of at most 48,000 characters (what fits in an issue);
- a name of at most 100 characters and an answer of at most 4,000;
- `MAX_SHARES_PER_DAY` shares a day in all.

## One-time setup

No domain is needed for the add-ons that carry this dialog. Anyone on the team with a free Cloudflare
account can run it; the add-on finds the service's address in
[`docs/scripts/share/service.json`](../../docs/scripts/share/service.json) on archicad-api.com, so the
address can change without a new add-on release.

The add-ons already released, 2.0.1 to 2.2.0, never read that file: they have
`https://share.archicad-api.com` built in. They reach the Worker only once that address points at it,
which needs whoever controls the archicad-api.com domain's DNS (a custom domain on the Worker,
*Workers & Pages > the Worker > Settings > Domains & Routes*). Until then they keep opening the
website's Share page, which still works, and their users get the new dialog with their next update.

1. **A GitHub account for the service.** Create a dedicated GitHub account, for example
   `tapir-share`, and give it read access to the repository (or make it a member with triage
   rights). Its issues and comments start the issue bot like a person's.
2. **Its token.** In that account, *Settings → Developer settings → Fine-grained tokens*: resource
   owner `ENZYME-APD`, **only** the repository `tapir-archicad-automation`, repository permission
   **Issues: Read and write** and nothing else. Give it an expiry and note the date to renew it.
3. **The issue bot must not credit that account.** In `.github/workflows/claude_issue_triage.yml`,
   the "Name the issue's author" steps credit the issue's author with a `Co-authored-by` trailer.
   Set the repository variable `SHARE_SERVICE_LOGIN` to the account's login: those steps then treat
   its issues like a bot's, and the person named in the issue is credited instead.
4. **Deploy.**

   ```bash
   cd tools/share-service
   npx wrangler kv namespace create SHARE_COUNTS   # put the id it prints in wrangler.toml
   npx wrangler deploy
   npx wrangler secret put GITHUB_TOKEN             # the token from step 2
   npx wrangler secret put SHARE_KEY_SECRET         # e.g. the output of: openssl rand -hex 32
   ```

   Wrangler prints the address, `https://tapir-share.<account>.workers.dev`.
5. **Switch sharing on.** Put that address in `docs/scripts/share/service.json`
   (`{"url": "https://tapir-share.<account>.workers.dev"}`) in a pull request. Once it is merged,
   add-ons with the simpler Share dialog send their shares there. Emptying `url` switches sharing off
   again: the add-on then opens the website's Share page.

## Testing

**Offline**, with no GitHub or Cloudflare access:

```bash
node --test worker.test.js
```

**With Archicad**, against a local copy of the service:
1. Run `npx wrangler dev` in this folder, with `GITHUB_TOKEN` and `SHARE_KEY_SECRET` in a
   `.dev.vars` file (never committed). Point `GITHUB_REPOSITORY` at a test repository of your own, so the test issue does not land here.
2. Set `"shareServiceUrl": "http://localhost:8787"` in `Documents/Tapir/config.json`.
3. Share a script from Archicad.
