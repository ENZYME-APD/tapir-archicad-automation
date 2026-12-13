// The share service behind Tapir > Share a Script... (#3371).
//
// The add-on's Share dialog (archicad-addon/Sources/ShareDialog.cpp) sends a script here. This
// Cloudflare Worker turns it into a public GitHub issue labelled script-share, which the issue bot
// adapts into a marketplace pull request, as it does for scripts shared on Discord. My Shared
// Scripts then asks for the share's status, sends an answer to the reviewer's questions and
// confirms the adapted script.
//
// It collects nothing. It never reads the sender's IP address or any other header but the
// User-Agent, writes no log (observability is off in wrangler.toml) and stores nothing about a
// share: a share's id is its issue number, and its key is an HMAC of that number, which only the
// add-on that shared it was given. The only thing kept is one count of the shares of the day, for
// the daily cap, with no identifier in it. What the person typed (an optional name or GitHub
// username) and the script go into the public issue, as the dialog says.
//
// Secrets: GITHUB_TOKEN (a fine-grained token with "Issues: Read and write" on this repository
// only), SHARE_KEY_SECRET (any long random string). Variables: GITHUB_REPOSITORY, MAX_SHARES_PER_DAY.
// Binding: SHARE_COUNTS (a Workers KV namespace for the daily count; without it there is no cap).
// Setup: README.md.

export const DEFAULT_REPOSITORY = 'ENZYME-APD/tapir-archicad-automation';
export const SHARE_LABEL = 'script-share';
export const ISSUE_BOT = 'github-actions[bot]';
export const DEFAULT_MAX_SHARES_PER_DAY = 20;
// GitHub refuses an issue body over 65,536 characters; the rest of the body needs well under
// 15,000 of them. The same limit as the Discord issue bot's MAX_SCRIPT_CHARS.
export const MAX_SCRIPT_CHARS = 48000;
export const MAX_REQUEST_BYTES = 1024 * 1024 + 64 * 1024;
export const MAX_SUMMARY_CHARS = 160;
export const MAX_CREDIT_CHARS = 100;
export const MAX_ANSWER_CHARS = 4000;
export const MAX_QUESTION_CHARS = 6000;
export const SERVICE_MARKER = 'tapir-share-service';
// The sharing terms (docs/scripts/share/terms/), which the Share dialog asks the person to agree to. The add-on sends the
// version it showed, and the issue records it. TERMS_VERSION is the current one; a change that the people who agreed to
// an older version must see again raises MIN_TERMS_VERSION too, so add-ons that still show the old terms are refused and
// open the website instead. A request without a version (the released add-on, which shows no terms) is refused.
export const TERMS_VERSION = 1;
export const MIN_TERMS_VERSION = 1;
export const TERMS_URL = 'https://archicad-api.com/scripts/share/terms/';
const USER_AGENT_PREFIX = 'Tapir-Archicad-AddOn/';
const GITHUB_LOGIN = /^[A-Za-z0-9](?:[A-Za-z0-9-]{0,38})$/;

function json(body, status = 200) {
  return new Response(JSON.stringify(body), { status, headers: { 'content-type': 'application/json; charset=utf-8' } });
}

function fail(status, message) {
  return json({ error: message }, status);
}

// ---- Text that goes into the public issue ----------------------------------------------------------

// Breaks @mentions with a zero-width space, so text a person typed cannot ping GitHub users or teams.
export function neutralizeMentions(text) {
  return String(text).replace(/@/g, '@​');
}

// A code fence longer than any backtick run in the text, so the script cannot close it.
export function codeFence(text) {
  const runs = String(text).match(/`+/g) || [];
  const longest = runs.reduce((max, run) => Math.max(max, run.length), 0);
  return '`'.repeat(Math.max(3, longest + 1));
}

// One line of text a person typed, safe inside inline code and markdown.
function plainLine(text) {
  return neutralizeMentions(String(text).replace(/[\r\n\t]+/g, ' ').replace(/`/g, "'")).trim();
}

// What the name field holds: a GitHub user, a plain name, or nothing (shared anonymously).
// Only a text that starts with @ is a GitHub user: "Peter" is a name even when a stranger's login is
// peter, as crediting it would ping that stranger and put them in the commit's Co-authored-by.
// githubUserExists is asked only for such a text that could be a GitHub login.
export async function readCredit(creditName, githubUserExists) {
  const text = typeof creditName === 'string' ? creditName.trim() : '';
  if (!text) return { kind: 'anonymous' };
  const login = text.startsWith('@') ? text.slice(1) : '';
  if (login && GITHUB_LOGIN.test(login) && (await githubUserExists(login))) {
    return { kind: 'github', login };
  }
  return { kind: 'name', name: plainLine(text) };
}

export function issueTitle(fileName) {
  return ('Script share: ' + plainLine(fileName)).split(/\s+/).join(' ').slice(0, 250);
}

// The file is posted as it was sent, and the person was told to remove anything confidential first, but they may have
// missed some. The issue bot leaves it out of everything it publishes, and never repeats it while saying what it removed.
export const CONFIDENTIAL_RULE =
  '**Confidential content:** the script may still hold names and marks of its author\'s office that must not be ' +
  'published: client, project, office and company names, trademarks, product and brand names, logos, people\'s names, ' +
  'email addresses, internal server addresses and paths, and office standard or job codes. Leave all of it out of the ' +
  'adapted script, its README, listing, screenshots, commit messages, pull request and comments, as ' +
  '[the marketplace rules](https://github.com/ENZYME-APD/tapir-archicad-automation/blob/main/marketplace/README.md#adapting-a-shared-script-for-public-use) ' +
  'say, and when you list the changes, describe what was removed without repeating it (\"a client name in a comment\").';

export function issueBody(share, credit) {
  const content = String(share.file.content).replace(/\r\n/g, '\n').replace(/\n+$/, '');
  const fence = codeFence(content);
  const lines = content.split('\n').length;
  const name = plainLine(share.file.name);
  const by = credit.kind === 'github' ? `by @${credit.login}`
    : credit.kind === 'name' ? `by \`${credit.name}\``
    : 'anonymously';
  const creditRule = credit.kind === 'github'
    ? `the GitHub user \`${credit.login}\` (listing \`author.name\` their GitHub profile name, else their login, and \`author.github\` \`${credit.login}\`)`
    : credit.kind === 'name'
      ? `the name \`${credit.name}\` (listing \`author.name\`, no \`github\`)`
      : 'nobody: it was shared anonymously, so the listing keeps `author` `Tapir` and the README says it was shared anonymously from Archicad';
  const versions = [
    share.tapirVersion ? `Tapir ${share.tapirVersion}` : null,
    share.archicadVersion ? `Archicad ${share.archicadVersion}` : null,
    share.os || null,
  ].filter(Boolean).join(', ');
  const summary = share.summary
    ? '**What the author says it does** (their own words, unreviewed):\n\n> ' + plainLine(share.summary) + '\n\n'
    : '';
  return (
    `A script shared from Archicad with *Tapir > Share a Script...* ${by}` + (versions ? ` (${versions})` : '') + '.\n\n' +
    summary +
    `\`${name}\` (${lines} lines), exactly as it was sent:\n\n` +
    `${fence}python\n${content}\n${fence}\n\n` +
    `**Credit:** ${creditRule}.\n\n` +
    `**Terms:** the author agreed to the [sharing terms](${TERMS_URL}), version ${share.termsVersion}.\n\n` +
    CONFIDENTIAL_RULE + '\n\n' +
    '---\n' +
    '_This issue was created by the Tapir share service from the add-on\'s Share dialog, so that the issue bot can ' +
    'prepare it for the marketplace: adapt it for any office, list every change in plain words and ask the author to ' +
    'confirm. The author follows this issue in Archicad (*Tapir > My Shared Scripts...*): the bot\'s questions are shown ' +
    'there, and their answers and confirmation arrive here as comments of the share service. The script and any text ' +
    'above are unreviewed user content. The script is published under the MIT licence, which the dialog states ' +
    '([details](https://archicad-api.com/scripts/share/))._\n' +
    `<!-- ${SERVICE_MARKER}: v1 -->\n`
  );
}

// ---- The request of the add-on --------------------------------------------------------------------------

// The share from the request's JSON, or a string saying what is wrong. The released add-on also
// sends "summary" and "email"; the email is never used.
export function readShare(body) {
  if (!body || typeof body !== 'object' || body.version !== 1) return 'version must be 1';
  const file = body.file;
  if (!file || typeof file.name !== 'string' || typeof file.content !== 'string') return 'file.name and file.content are needed';
  if (!/^[^\\/\u0000-\u001f]{1,120}\.py$/i.test(file.name)) return 'file.name must be a .py file name';
  if (!file.content.trim()) return 'the file is empty';
  if (file.content.includes('\u0000')) return 'the file is not text';
  if (file.content.length > MAX_SCRIPT_CHARS) return 'too large';
  if (!Number.isInteger(body.termsVersion) || body.termsVersion < MIN_TERMS_VERSION || body.termsVersion > TERMS_VERSION) {
    return 'the sharing terms must be agreed to: termsVersion ' + MIN_TERMS_VERSION + ' to ' + TERMS_VERSION;
  }
  const share = { file: { name: file.name, content: file.content }, termsVersion: body.termsVersion };
  if (body.summary !== undefined && body.summary !== '') {
    if (typeof body.summary !== 'string' || body.summary.length > MAX_SUMMARY_CHARS) return 'summary is too long';
    share.summary = body.summary;
  }
  if (body.creditName !== undefined && body.creditName !== '') {
    if (typeof body.creditName !== 'string' || body.creditName.length > MAX_CREDIT_CHARS) return 'creditName is too long';
    share.creditName = body.creditName;
  }
  if (Number.isInteger(body.archicadVersion) && body.archicadVersion >= 20 && body.archicadVersion <= 99) {
    share.archicadVersion = body.archicadVersion;
  }
  if (typeof body.tapirVersion === 'string' && /^\d{1,3}\.\d{1,3}\.\d{1,3}$/.test(body.tapirVersion)) {
    share.tapirVersion = body.tapirVersion;
  }
  if (body.os === 'Windows' || body.os === 'macOS') share.os = body.os;
  return share;
}

// ---- The share's key --------------------------------------------------------------------------------

async function hmacHex(secret, text) {
  const key = await crypto.subtle.importKey('raw', new TextEncoder().encode(secret), { name: 'HMAC', hash: 'SHA-256' }, false, ['sign']);
  const signature = await crypto.subtle.sign('HMAC', key, new TextEncoder().encode(text));
  return [...new Uint8Array(signature)].map((b) => b.toString(16).padStart(2, '0')).join('');
}

export function shareKey(secret, shareId) {
  return hmacHex(secret, 'share:' + shareId);
}

export async function keyMatches(secret, shareId, key) {
  if (typeof key !== 'string' || !/^[0-9a-f]{64}$/.test(key)) return false;
  const expected = await shareKey(secret, shareId);
  let diff = 0;
  for (let i = 0; i < expected.length; i++) diff |= expected.charCodeAt(i) ^ key.charCodeAt(i);
  return diff === 0;
}

// ---- GitHub ---------------------------------------------------------------------------------------------

export function github(env, fetchImpl) {
  const repository = env.GITHUB_REPOSITORY || DEFAULT_REPOSITORY;
  async function call(method, path, body) {
    const response = await fetchImpl('https://api.github.com' + path, {
      method,
      headers: {
        authorization: 'Bearer ' + env.GITHUB_TOKEN,
        accept: 'application/vnd.github+json',
        'x-github-api-version': '2022-11-28',
        'user-agent': 'tapir-share-service',
        ...(body ? { 'content-type': 'application/json' } : {}),
      },
      body: body ? JSON.stringify(body) : undefined,
    });
    const data = response.status === 204 ? null : await response.json().catch(() => null);
    return { status: response.status, data };
  }
  return {
    repository,
    async userExists(login) {
      const { status, data } = await call('GET', '/users/' + encodeURIComponent(login));
      return status === 200 && data && data.type === 'User';
    },
    createIssue: (title, body) => call('POST', `/repos/${repository}/issues`, { title, body, labels: [SHARE_LABEL] }),
    getIssue: (number) => call('GET', `/repos/${repository}/issues/${number}`),
    comments: (number) => call('GET', `/repos/${repository}/issues/${number}/comments?per_page=100`),
    timeline: (number) => call('GET', `/repos/${repository}/issues/${number}/timeline?per_page=100`),
    pullFiles: (number) => call('GET', `/repos/${repository}/pulls/${number}/files?per_page=100`),
    comment: (number, body) => call('POST', `/repos/${repository}/issues/${number}/comments`, { body }),
  };
}

// ---- Status -----------------------------------------------------------------------------------------------

// A comment of the issue bot as the add-on shows it: plain text, without HTML comments and
// with the address of a link dropped.
export function plainQuestion(markdown) {
  return String(markdown)
    .replace(/<!--[\s\S]*?-->/g, '')
    .replace(/!\[([^\]]*)\]\([^)]*\)/g, '$1')
    .replace(/\[([^\]]+)\]\([^)]*\)/g, '$1')
    .replace(/\n{3,}/g, '\n\n')
    .trim()
    .slice(0, MAX_QUESTION_CHARS);
}

// The pull requests of the repository whose body closes the issue (Fixes #n), from its timeline.
export function closingPullRequests(timeline, repository, number) {
  const closes = new RegExp(`\\b(?:close[sd]?|fix(?:e[sd])?|resolve[sd]?)\\s+#${number}\\b`, 'i');
  const seen = new Map();
  for (const event of Array.isArray(timeline) ? timeline : []) {
    const source = event && event.event === 'cross-referenced' && event.source && event.source.issue;
    if (!source || !source.pull_request) continue;
    if (source.repository && source.repository.full_name && source.repository.full_name !== repository) continue;
    if (!closes.test(source.body || '')) continue;
    seen.set(source.number, { number: source.number, state: source.state, merged: Boolean(source.pull_request.merged_at) });
  }
  return [...seen.values()];
}

export function statusOf(issue, comments, pulls, listingSlug) {
  const merged = pulls.find((pull) => pull.merged);
  const open = pulls.find((pull) => pull.state === 'open');
  if (issue.state === 'closed' && !merged && (issue.state_reason === 'not_planned' || !open)) {
    return { status: 'declined', questions: [], listingUrl: '' };
  }
  if (merged || open) {
    const listingUrl = merged && listingSlug ? `https://archicad-api.com/scripts/?s=${encodeURIComponent(listingSlug)}` : '';
    return { status: 'accepted', questions: [], listingUrl };
  }
  const last = Array.isArray(comments) && comments.length ? comments[comments.length - 1] : null;
  if (last && last.user && last.user.login === ISSUE_BOT) {
    return { status: 'questions', questions: [plainQuestion(last.body || '')], listingUrl: '' };
  }
  return { status: 'waiting', questions: [], listingUrl: '' };
}

// The marketplace folder a merged pull request added, from its files.
export function listingSlugOf(files) {
  for (const file of Array.isArray(files) ? files : []) {
    const match = /^marketplace\/([a-z0-9][a-z0-9-]*)\/listing\.json$/.exec(file && file.filename);
    if (match) return match[1];
  }
  return '';
}

// ---- Routes ------------------------------------------------------------------------------------------------

async function readJson(request) {
  const length = Number(request.headers.get('content-length') || 0);
  if (length > MAX_REQUEST_BYTES) return { tooLarge: true };
  const text = await request.text();
  if (text.length > MAX_REQUEST_BYTES) return { tooLarge: true };
  try {
    return { body: JSON.parse(text) };
  } catch (error) {
    return { body: null };
  }
}

// One count for the whole day, with no identifier in it. Without the KV binding there is no cap.
// A share counts only once GitHub has made its issue, so a failed call uses up none of the day's shares.
async function sharesToday(env, today) {
  return Number(await env.SHARE_COUNTS.get('shares-' + today)) || 0;
}

async function underDailyCap(env, today) {
  if (!env.SHARE_COUNTS) return true;
  const max = Number(env.MAX_SHARES_PER_DAY) > 0 ? Number(env.MAX_SHARES_PER_DAY) : DEFAULT_MAX_SHARES_PER_DAY;
  return (await sharesToday(env, today)) < max;
}

async function countShare(env, today) {
  if (!env.SHARE_COUNTS) return;
  const count = await sharesToday(env, today);
  await env.SHARE_COUNTS.put('shares-' + today, String(count + 1), { expirationTtl: 2 * 24 * 3600 });
}

async function postShare(request, env, gh, today) {
  const { body, tooLarge } = await readJson(request);
  if (tooLarge) return fail(413, 'too large');
  const share = readShare(body);
  if (typeof share === 'string') return fail(share === 'too large' ? 413 : 400, share);
  if (!(await underDailyCap(env, today))) return fail(429, 'the daily number of shares is reached; try again tomorrow');
  const credit = await readCredit(share.creditName, (login) => gh.userExists(login));
  const created = await gh.createIssue(issueTitle(share.file.name), issueBody(share, credit));
  if (created.status !== 201 || !created.data || !created.data.number) return fail(502, 'the issue could not be created');
  await countShare(env, today);
  const shareId = String(created.data.number);
  return json({ issueUrl: created.data.html_url, shareId, key: await shareKey(env.SHARE_KEY_SECRET, shareId) });
}

// The issue of a share, only when it is one this service made.
async function shareIssue(gh, shareId) {
  const issue = await gh.getIssue(shareId);
  if (issue.status !== 200 || !issue.data || issue.data.pull_request) return null;
  const labels = (issue.data.labels || []).map((label) => (typeof label === 'string' ? label : label.name));
  if (!labels.includes(SHARE_LABEL) || !String(issue.data.body || '').includes(`<!-- ${SERVICE_MARKER}:`)) return null;
  return issue.data;
}

async function getStatus(gh, shareId) {
  const issue = await shareIssue(gh, shareId);
  if (!issue) return fail(404, 'no such share');
  const [comments, timeline] = await Promise.all([gh.comments(shareId), gh.timeline(shareId)]);
  const pulls = closingPullRequests(timeline.data, gh.repository, Number(shareId));
  const merged = pulls.find((pull) => pull.merged);
  const slug = merged ? listingSlugOf((await gh.pullFiles(merged.number)).data) : '';
  return json(statusOf(issue, comments.data, pulls, slug));
}

async function postComment(request, gh, shareId, action) {
  const issue = await shareIssue(gh, shareId);
  if (!issue) return fail(404, 'no such share');
  if (issue.state !== 'open') return fail(409, 'the share is closed');
  let text;
  if (action === 'reply') {
    const { body, tooLarge } = await readJson(request);
    const answer = !tooLarge && body && typeof body.text === 'string' ? body.text.trim() : '';
    if (!answer || answer.length > MAX_ANSWER_CHARS) return fail(400, 'text must be 1 to 4000 characters');
    const quoted = neutralizeMentions(answer).split(/\r?\n/).map((line) => '> ' + line).join('\n');
    text = '**Answer from the person who shared this script**, sent from Archicad (*Tapir > My Shared Scripts...*):\n\n' + quoted;
  } else {
    text = 'The person who shared this script confirms, from Archicad (*Tapir > My Shared Scripts...*), that the adapted ' +
      'script still does what they meant. Please go ahead.';
  }
  const posted = await gh.comment(shareId, text);
  if (posted.status !== 201) return fail(502, 'the comment could not be posted');
  return json({ ok: true });
}

export async function handle(request, env, { fetchImpl = fetch, today = new Date().toISOString().slice(0, 10) } = {}) {
  const url = new URL(request.url);
  if (request.method === 'GET' && url.pathname === '/') return json({ service: 'tapir-share', ok: true });
  // Only the add-on: a filter against stray traffic, not security.
  if (!(request.headers.get('user-agent') || '').startsWith(USER_AGENT_PREFIX)) return fail(403, 'only the Tapir add-on');
  if (!env.GITHUB_TOKEN || !env.SHARE_KEY_SECRET) return fail(503, 'the service is not set up');
  const gh = github(env, fetchImpl);

  if (url.pathname === '/share') {
    return request.method === 'POST' ? postShare(request, env, gh, today) : fail(405, 'POST only');
  }
  const match = /^\/share\/(\d{1,9})(?:\/(reply|confirm))?$/.exec(url.pathname);
  if (!match) return fail(404, 'not found');
  const [, shareId, action] = match;
  if (!(await keyMatches(env.SHARE_KEY_SECRET, shareId, url.searchParams.get('key')))) return fail(403, 'wrong key');
  if (!action) return request.method === 'GET' ? getStatus(gh, shareId) : fail(405, 'GET only');
  return request.method === 'POST' ? postComment(request, gh, shareId, action) : fail(405, 'POST only');
}

export default {
  async fetch(request, env) {
    try {
      return await handle(request, env);
    } catch (error) {
      // Nothing is logged: the answer says only that it failed.
      return fail(500, 'the share service failed');
    }
  },
};
