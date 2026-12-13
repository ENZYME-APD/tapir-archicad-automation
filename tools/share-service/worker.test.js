// Offline tests of the share service: node --test worker.test.js
import test from 'node:test';
import assert from 'node:assert/strict';
import worker, {
  CONFIDENTIAL_RULE, closingPullRequests, codeFence, handle, issueBody, keyMatches, listingSlugOf, neutralizeMentions,
  plainQuestion, readCredit, readShare, shareKey, statusOf, MAX_SCRIPT_CHARS, TERMS_VERSION,
} from './worker.js';

const ENV = { GITHUB_TOKEN: 'ghp_test', SHARE_KEY_SECRET: 'secret-for-tests' };
const UA = 'Tapir-Archicad-AddOn/2.1.1';
const REPO = 'ENZYME-APD/tapir-archicad-automation';

function share(extra = {}) {
  return { version: 1, file: { name: 'CountWalls.py', content: 'print("hi")\n' }, termsVersion: 1, archicadVersion: 29, tapirVersion: '2.1.1', os: 'Windows', ...extra };
}

function request(method, path, body, { ua = UA, headers = {} } = {}) {
  return new Request('https://share.example' + path, {
    method,
    headers: { 'user-agent': ua, 'content-type': 'application/json', ...headers },
    body: body === undefined ? undefined : typeof body === 'string' ? body : JSON.stringify(body),
  });
}

// A fake GitHub: answers by method and path, and records every call.
function fakeGitHub(routes) {
  const calls = [];
  const fetchImpl = async (url, init) => {
    const path = url.replace('https://api.github.com', '');
    calls.push({ method: init.method, path, body: init.body ? JSON.parse(init.body) : undefined, headers: init.headers });
    const answer = routes[`${init.method} ${path}`];
    const [status, data] = typeof answer === 'function' ? answer(init) : answer || [404, { message: 'Not Found' }];
    return new Response(data === null ? null : JSON.stringify(data), { status });
  };
  return { calls, fetchImpl };
}

function kv() {
  const store = new Map();
  return { store, get: async (k) => store.get(k) ?? null, put: async (k, v) => { store.set(k, v); } };
}

const SHARE_ISSUE = { number: 42, state: 'open', labels: [{ name: 'script-share' }], body: 'x\n<!-- tapir-share-service: v1 -->\n' };

test('a share becomes a script-share issue and the answer has the issue, its id and its key', async () => {
  const gh = fakeGitHub({ [`POST /repos/${REPO}/issues`]: [201, { number: 42, html_url: 'https://github.com/' + REPO + '/issues/42' }] });
  const response = await handle(request('POST', '/share', share({ creditName: '' })), ENV, { fetchImpl: gh.fetchImpl, today: '2026-12-04' });
  assert.equal(response.status, 200);
  const answer = await response.json();
  assert.deepEqual(answer, { issueUrl: 'https://github.com/' + REPO + '/issues/42', shareId: '42', key: await shareKey(ENV.SHARE_KEY_SECRET, '42') });
  const created = gh.calls.find((c) => c.method === 'POST');
  assert.equal(created.body.title, 'Script share: CountWalls.py');
  assert.deepEqual(created.body.labels, ['script-share']);
  assert.match(created.body.body, /shared from Archicad with \*Tapir > Share a Script\.\.\.\* anonymously \(Tapir 2\.1\.1, Archicad 29, Windows\)/);
  assert.match(created.body.body, /```python\nprint\("hi"\)\n```/);
  assert.match(created.body.body, /listing keeps `author` `Tapir`/);
  assert.match(created.body.body, /<!-- tapir-share-service: v1 -->/);
});

test('a request with the released add-on\'s summary and email works, and the email is never used', async () => {
  const gh = fakeGitHub({
    'GET /users/Jane%20Doe': [404, {}],
    [`POST /repos/${REPO}/issues`]: [201, { number: 7, html_url: 'https://github.com/' + REPO + '/issues/7' }],
  });
  const body = share({ summary: 'Counts @everyone\'s walls', creditName: 'Jane Doe', email: 'jane@example.com' });
  const response = await handle(request('POST', '/share', body), ENV, { fetchImpl: gh.fetchImpl, today: '2026-12-04' });
  assert.equal(response.status, 200);
  const issue = gh.calls.find((c) => c.method === 'POST').body.body;
  assert.ok(!issue.includes('jane@example.com'));
  assert.ok(!issue.includes('example.com'));
  assert.match(issue, /by `Jane Doe`/);
  assert.match(issue, /> Counts @​everyone's walls/);
  assert.ok(gh.calls.every((c) => !JSON.stringify(c).includes('jane@')));
});

test('only a name that starts with @ is credited as a GitHub user', async () => {
  const asked = [];
  const exists = async (login) => { asked.push(login); return login === 'octocat'; };
  assert.deepEqual(await readCredit('@octocat', exists), { kind: 'github', login: 'octocat' });
  // A plain name is never looked up, even when a stranger has it as their login.
  assert.deepEqual(await readCredit('octocat', exists), { kind: 'name', name: 'octocat' });
  assert.deepEqual(await readCredit('Peter', exists), { kind: 'name', name: 'Peter' });
  assert.deepEqual(asked, ['octocat']);
  const unknown = await readCredit('@nobody-here', async () => false);
  assert.equal(unknown.kind, 'name');
  assert.ok(!unknown.name.startsWith('@n'), 'an unknown @login pings no one');
  assert.deepEqual(await readCredit('  ', async () => true), { kind: 'anonymous' });
  assert.deepEqual(await readCredit(undefined, async () => true), { kind: 'anonymous' });
  const body = issueBody(readShare(share()), { kind: 'github', login: 'octocat' });
  assert.match(body, /by @octocat/);
  assert.match(body, /`author\.github` `octocat`/);
});

test('a name cannot ping anyone or break out of its code span', async () => {
  const credit = await readCredit('@team `x`\n# heading', async () => false);
  assert.equal(credit.kind, 'name');
  assert.ok(!credit.name.includes('`'));
  assert.ok(!credit.name.includes('\n'));
  assert.ok(credit.name.includes('@​'));
});

test('the script cannot close its code fence', () => {
  assert.equal(codeFence('a ``` b'), '````');
  assert.equal(codeFence('plain'), '```');
  const body = issueBody(readShare(share({ file: { name: 'x.py', content: 'print("```")' } })), { kind: 'anonymous' });
  assert.match(body, /````python\nprint\("```"\)\n````/);
});

test('requests that are not a script are refused', async () => {
  const bad = [
    [{ ...share(), version: 2 }, 400],
    [share({ file: { name: 'notes.txt', content: 'x' } }), 400],
    [share({ file: { name: '../evil.py', content: 'x' } }), 400],
    [share({ file: { name: 'a.py', content: '   ' } }), 400],
    [share({ file: { name: 'a.py', content: 'a\u0000b' } }), 400],
    [share({ file: { name: 'a.py', content: 'x'.repeat(MAX_SCRIPT_CHARS + 1) } }), 413],
    [share({ summary: 'x'.repeat(161) }), 400],
    [share({ creditName: 'x'.repeat(101) }), 400],
    ['not json', 400],
  ];
  for (const [body, status] of bad) {
    const gh = fakeGitHub({});
    const response = await handle(request('POST', '/share', body), ENV, { fetchImpl: gh.fetchImpl });
    assert.equal(response.status, status, JSON.stringify(body).slice(0, 80));
    assert.equal(gh.calls.length, 0);
  }
});

test('only the add-on is answered, and only when the service is set up', async () => {
  const gh = fakeGitHub({});
  assert.equal((await handle(request('POST', '/share', share(), { ua: 'curl/8' }), ENV, { fetchImpl: gh.fetchImpl })).status, 403);
  assert.equal((await handle(request('POST', '/share', share()), {}, { fetchImpl: gh.fetchImpl })).status, 503);
  assert.equal((await handle(request('GET', '/share', undefined), ENV, { fetchImpl: gh.fetchImpl })).status, 405);
  assert.equal((await handle(request('GET', '/', undefined, { ua: 'x' }), ENV, { fetchImpl: gh.fetchImpl })).status, 200);
  assert.equal(gh.calls.length, 0);
});

test('the service reads no header but the User-Agent, so no address is ever seen', async () => {
  const gh = fakeGitHub({ [`POST /repos/${REPO}/issues`]: [201, { number: 3, html_url: 'https://github.com/' + REPO + '/issues/3' }] });
  const seen = [];
  const req = request('POST', '/share', share(), { headers: { 'cf-connecting-ip': '203.0.113.9', 'x-forwarded-for': '203.0.113.9' } });
  const headers = req.headers;
  const original = headers.get.bind(headers);
  headers.get = (name) => { seen.push(name.toLowerCase()); return original(name); };
  await handle(req, ENV, { fetchImpl: gh.fetchImpl, today: '2026-12-04' });
  assert.deepEqual([...new Set(seen)].sort(), ['content-length', 'user-agent']);
  assert.ok(gh.calls.every((c) => !JSON.stringify(c).includes('203.0.113.9')));
});

test('the daily cap is one count for the day, with no identifier', async () => {
  const store = kv();
  const env = { ...ENV, SHARE_COUNTS: store, MAX_SHARES_PER_DAY: '2' };
  const gh = fakeGitHub({ [`POST /repos/${REPO}/issues`]: [201, { number: 1, html_url: 'https://github.com/' + REPO + '/issues/1' }] });
  const statuses = [];
  for (let i = 0; i < 3; i++) {
    statuses.push((await handle(request('POST', '/share', share()), env, { fetchImpl: gh.fetchImpl, today: '2026-12-04' })).status);
  }
  assert.deepEqual(statuses, [200, 200, 429]);
  assert.deepEqual([...store.store.keys()], ['shares-2026-12-04']);
  assert.equal(store.store.get('shares-2026-12-04'), '2');
});

test('a share GitHub refused uses up none of the day', async () => {
  const store = kv();
  const env = { ...ENV, SHARE_COUNTS: store, MAX_SHARES_PER_DAY: '1' };
  const refused = fakeGitHub({ [`POST /repos/${REPO}/issues`]: [500, { message: 'down' }] });
  assert.equal((await handle(request('POST', '/share', share()), env, { fetchImpl: refused.fetchImpl, today: '2026-12-04' })).status, 502);
  assert.equal(store.store.get('shares-2026-12-04'), undefined);
  const gh = fakeGitHub({ [`POST /repos/${REPO}/issues`]: [201, { number: 1, html_url: 'https://github.com/' + REPO + '/issues/1' }] });
  assert.equal((await handle(request('POST', '/share', share()), env, { fetchImpl: gh.fetchImpl, today: '2026-12-04' })).status, 200);
  assert.equal(store.store.get('shares-2026-12-04'), '1');
});

test('a GitHub failure is not a share: the add-on falls back to the website', async () => {
  const gh = fakeGitHub({ [`POST /repos/${REPO}/issues`]: [403, { message: 'no' }] });
  const response = await handle(request('POST', '/share', share()), ENV, { fetchImpl: gh.fetchImpl, today: '2026-12-04' });
  assert.equal(response.status, 502);
});

test('the key is the HMAC of the id, and a wrong one is refused before GitHub is asked', async () => {
  const key = await shareKey(ENV.SHARE_KEY_SECRET, '42');
  assert.match(key, /^[0-9a-f]{64}$/);
  assert.ok(await keyMatches(ENV.SHARE_KEY_SECRET, '42', key));
  assert.ok(!(await keyMatches(ENV.SHARE_KEY_SECRET, '43', key)));
  assert.ok(!(await keyMatches(ENV.SHARE_KEY_SECRET, '42', 'nope')));
  const gh = fakeGitHub({});
  const response = await handle(request('GET', '/share/42?key=' + '0'.repeat(64)), ENV, { fetchImpl: gh.fetchImpl });
  assert.equal(response.status, 403);
  assert.equal(gh.calls.length, 0);
});

async function status(issue, comments, timeline, files = []) {
  const key = await shareKey(ENV.SHARE_KEY_SECRET, '42');
  const gh = fakeGitHub({
    [`GET /repos/${REPO}/issues/42`]: [200, issue],
    [`GET /repos/${REPO}/issues/42/comments?per_page=100`]: [200, comments],
    [`GET /repos/${REPO}/issues/42/timeline?per_page=100`]: [200, timeline],
    [`GET /repos/${REPO}/pulls/50/files?per_page=100`]: [200, files],
  });
  const response = await handle(request('GET', '/share/42?key=' + key), ENV, { fetchImpl: gh.fetchImpl });
  return { code: response.status, body: await response.json() };
}

const pr = (state, merged, body = 'Fixes #42') => ({ event: 'cross-referenced', source: { issue: { number: 50, state, body, repository: { full_name: REPO }, pull_request: { merged_at: merged ? '2026-12-05T00:00:00Z' : null } } } });

test('status: waiting, questions, accepted with its listing, declined', async () => {
  assert.deepEqual((await status(SHARE_ISSUE, [], [])).body, { status: 'waiting', questions: [], listingUrl: '' });

  const asked = await status(SHARE_ISSUE, [{ user: { login: 'github-actions[bot]' }, body: 'Which layer? See [the docs](https://x).\n<!-- marker -->' }], []);
  assert.equal(asked.body.status, 'questions');
  assert.deepEqual(asked.body.questions, ['Which layer? See the docs.']);

  const answered = await status(SHARE_ISSUE, [{ user: { login: 'github-actions[bot]' }, body: 'q' }, { user: { login: 'tapir-share' }, body: 'a' }], []);
  assert.equal(answered.body.status, 'waiting');

  assert.equal((await status(SHARE_ISSUE, [], [pr('open', false)])).body.status, 'accepted');
  assert.equal((await status(SHARE_ISSUE, [], [pr('open', false, 'See #42')])).body.status, 'waiting');

  const listed = await status({ ...SHARE_ISSUE, state: 'closed', state_reason: 'completed' }, [], [pr('closed', true)],
    [{ filename: 'marketplace/count-walls/CountWalls.py' }, { filename: 'marketplace/count-walls/listing.json' }]);
  assert.deepEqual(listed.body, { status: 'accepted', questions: [], listingUrl: 'https://archicad-api.com/scripts/?s=count-walls' });

  assert.equal((await status({ ...SHARE_ISSUE, state: 'closed', state_reason: 'not_planned' }, [], [])).body.status, 'declined');
  assert.equal((await status({ ...SHARE_ISSUE, state: 'closed', state_reason: 'completed' }, [], [pr('closed', false)])).body.status, 'declined');
});

test('status is only given for issues this service made', async () => {
  assert.equal((await status({ ...SHARE_ISSUE, body: 'a Discord share' }, [], [])).code, 404);
  assert.equal((await status({ ...SHARE_ISSUE, labels: [] }, [], [])).code, 404);
  assert.equal((await status({ ...SHARE_ISSUE, pull_request: {} }, [], [])).code, 404);
});

test('a reply and a confirmation are comments the issue bot answers', async () => {
  const key = await shareKey(ENV.SHARE_KEY_SECRET, '42');
  const gh = fakeGitHub({
    [`GET /repos/${REPO}/issues/42`]: [200, SHARE_ISSUE],
    [`POST /repos/${REPO}/issues/42/comments`]: [201, { id: 1 }],
  });
  const reply = await handle(request('POST', '/share/42/reply?key=' + key, { text: 'Use layer A.\n@admin please' }), ENV, { fetchImpl: gh.fetchImpl });
  assert.equal(reply.status, 200);
  const confirm = await handle(request('POST', '/share/42/confirm?key=' + key, ''), ENV, { fetchImpl: gh.fetchImpl });
  assert.equal(confirm.status, 200);
  const posted = gh.calls.filter((c) => c.method === 'POST').map((c) => c.body.body);
  assert.match(posted[0], /^\*\*Answer from the person who shared this script\*\*/);
  assert.match(posted[0], /> Use layer A\.\n> @​admin please/);
  assert.match(posted[1], /confirms, from Archicad/);

  for (const text of ['', ' ', 'x'.repeat(4001)]) {
    const r = await handle(request('POST', '/share/42/reply?key=' + key, { text }), ENV, { fetchImpl: gh.fetchImpl });
    assert.equal(r.status, 400);
  }
});

test('a closed share takes no more comments', async () => {
  const key = await shareKey(ENV.SHARE_KEY_SECRET, '42');
  const gh = fakeGitHub({ [`GET /repos/${REPO}/issues/42`]: [200, { ...SHARE_ISSUE, state: 'closed' }] });
  const response = await handle(request('POST', '/share/42/confirm?key=' + key, ''), ENV, { fetchImpl: gh.fetchImpl });
  assert.equal(response.status, 409);
  assert.ok(gh.calls.every((c) => c.method === 'GET'));
});

test('helpers', () => {
  assert.equal(neutralizeMentions('@a @b'), '@​a @​b');
  assert.equal(plainQuestion('![img](u) [t](u) <!-- c -->\n\n\n\nx'), 'img t \n\nx');
  assert.equal(listingSlugOf([{ filename: 'docs/x' }]), '');
  assert.deepEqual(closingPullRequests([pr('open', false, 'resolves #42'), pr('open', false, 'fixes #420')], REPO, 42).length, 1);
  assert.equal(statusOf({ state: 'open' }, [], [], '').status, 'waiting');
});

test('the default export answers a failure without detail', async () => {
  const env = { ...ENV, GITHUB_REPOSITORY: REPO };
  const original = globalThis.fetch;
  globalThis.fetch = async () => { throw new Error('network down'); };
  try {
    const response = await worker.fetch(request('POST', '/share', share()), env);
    assert.equal(response.status, 500);
    assert.deepEqual(await response.json(), { error: 'the share service failed' });
  } finally {
    globalThis.fetch = original;
  }
});

test('the issue tells the issue bot to leave confidential content out without repeating it', () => {
  const body = issueBody(readShare(share()), { kind: 'anonymous' });
  assert.ok(body.includes(CONFIDENTIAL_RULE));
  assert.match(CONFIDENTIAL_RULE, /trademarks/);
  assert.match(CONFIDENTIAL_RULE, /without repeating it/);
});

test('a share without the agreed sharing terms is refused, and nothing is posted', async () => {
  for (const termsVersion of [undefined, 0, TERMS_VERSION + 1, '1', 1.5]) {
    const gh = fakeGitHub({});
    // The released add-on sends no termsVersion: it never showed the terms.
    const response = await handle(request('POST', '/share', share({ termsVersion })), ENV, { fetchImpl: gh.fetchImpl, today: '2026-12-04' });
    assert.equal(response.status, 400, String(termsVersion));
    assert.match((await response.json()).error, /sharing terms/);
    assert.equal(gh.calls.length, 0);
  }
});

test('the issue records the version of the sharing terms that was agreed to', () => {
  const body = issueBody(readShare(share()), { kind: 'anonymous' });
  assert.match(body, /\*\*Terms:\*\* the author agreed to the \[sharing terms\]\(https:\/\/archicad-api\.com\/scripts\/share\/terms\/\), version 1\./);
});
