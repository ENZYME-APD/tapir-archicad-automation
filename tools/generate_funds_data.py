"""Write funds.json, the donations Tapir received and what they were spent on, for the website's
Support page (docs/support/, read by docs/support/support.js).

The money is kept on Open Collective, where every donation and every expense (with its receipt) is
public. This reads the collective's public ledger through Open Collective's GraphQL API, which needs
no key for public data, and sums it up:

    {"version": 1,
     "generatedAt": "2026-12-05T03:17:00Z",
     "sample": false,
     "source": {"name": "Open Collective", "url": "https://opencollective.com/<slug>"},
     "currency": "EUR",
     "totals": {"in": 412000, "out": 268500, "balance": 143500},
     "months": [{"month": "2026-01", "in": 12000, "out": 9000}, ...],
     "categories": [{"name": "AI subscription", "out": 190000}, ...],
     "expenses": [{"date": "2026-11-30", "description": "...", "category": "AI subscription",
                   "amount": 19000, "url": "https://opencollective.com/<slug>/expenses/123"}, ...],
     "supporters": {"count": 41, "named": [{"name": "...", "url": "https://opencollective.com/..."}]}}

Amounts are whole cents of the collective's currency. months: every month from the first
transaction to the month of generatedAt, oldest first, months without money included. in: what
came into the collective (contributions, added funds, refunds back to it); out: what left it
(expenses paid, the host's and the payment processor's fees). categories: what went out, all time,
largest first; an expense's category comes from its tags (CATEGORIES), a fee is "Fees", anything
else "Other". expenses: the newest paid expenses, each linked to its page with the receipt.
In a sample every url is empty, so made-up figures link nowhere. supporters: everyone who contributed, counted once each, and by name only those who gave it
(not guests and incognito contributors), most given first, never with their amount.

    python tools/generate_funds_data.py --slug <collective> --out out/funds.json
    python tools/generate_funds_data.py --sample --out docs/support/funds-sample.json

--sample writes made-up figures (sample: true), which the Support page shows with a note until
the collective exists: open https://archicad-api.com/support/?sample to see them.
"""

import argparse
import collections
import datetime
import json
import os
import random
import sys
import urllib.error
import urllib.request

API = 'https://api.opencollective.com/graphql/v2'
SITE = 'https://opencollective.com'
EXPENSES_SHOWN = 12
NAMED_SHOWN = 60

# The category of an expense: the first whose tags it has (case ignored), else "Other".
CATEGORIES = [
    ('AI subscription', {'ai', 'ai subscription', 'claude', 'bots', 'subscription'}),
    ('Maintainer time', {'maintenance', 'maintainer', 'development', 'time', 'release'}),
    ('Website and domain', {'website', 'domain', 'hosting', 'web'}),
    ('Testing hardware', {'hardware', 'testing', 'test machine', 'mac'}),
]
FEES = 'Fees'
OTHER = 'Other'
FEE_KINDS = {'HOST_FEE', 'PAYMENT_PROCESSOR_FEE', 'PAYMENT_PROCESSOR_COVER', 'HOST_FEE_SHARE', 'PLATFORM_FEE'}

# Only fields that public data has; amounts are in the collective's currency, negative for a DEBIT.
QUERY = '''
query Funds ($slug: String!, $limit: Int!, $offset: Int!) {
  account (slug: $slug) { name slug currency }
  transactions (account: {slug: $slug}, limit: $limit, offset: $offset) {
    totalCount
    nodes {
      id kind type createdAt description isRefund isRefunded
      amount { valueInCents currency }
      fromAccount { name slug type }
      expense { legacyId description tags }
    }
  }
}
'''


def now ():
    return datetime.datetime.now (datetime.timezone.utc).replace (microsecond=0)


def iso (moment):
    return moment.strftime ('%Y-%m-%dT%H:%M:%SZ')


def category_of (tags):
    lowered = {str (tag).strip ().lower () for tag in tags or []}
    for name, keys in CATEGORIES:
        if lowered & keys:
            return name
    return OTHER


def is_named (account):
    """Whether a contributor gave a name to show: not a guest and not incognito."""
    slug = (account or {}).get ('slug') or ''
    name = (account or {}).get ('name') or ''
    return bool (slug and name) and not slug.startswith (('guest-', 'incognito')) and name.lower () not in ('incognito', 'guest')


def months_between (first, last):
    """Every 'YYYY-MM' from first to last, both included."""
    year, month = int (first[:4]), int (first[5:7])
    out = []
    while (year, month) <= (int (last[:4]), int (last[5:7])):
        out.append ('%04d-%02d' % (year, month))
        month += 1
        if month == 13:
            year, month = year + 1, 1
    return out


def summarise (account, transactions, generated_at, sample=False):
    """funds.json from the collective's account ({name, slug, currency}) and its transactions."""
    slug = account['slug']
    months = collections.defaultdict (lambda: {'in': 0, 'out': 0})
    categories = collections.Counter ()
    expenses = []
    given = collections.Counter ()
    names = {}
    contributors = set ()
    for node in sorted (transactions, key=lambda t: t['createdAt']):
        # A refunded donation, an expense marked unpaid and their fees cancel out: both the original
        # (isRefunded) and its refund (isRefund) are left out, so neither is counted in or out.
        if node.get ('isRefund') or node.get ('isRefunded'):
            continue
        cents = abs (int (node['amount']['valueInCents']))
        month = node['createdAt'][:7]
        if node['type'] == 'CREDIT':
            months[month]['in'] += cents
            source = node.get ('fromAccount') or {}
            if node['kind'] in ('CONTRIBUTION', 'ADDED_FUNDS') and source.get ('slug'):
                contributors.add (source['slug'])
                if is_named (source):
                    given[source['slug']] += cents
                    names[source['slug']] = source['name']
            continue
        months[month]['out'] += cents
        expense = node.get ('expense') or {}
        if node['kind'] in FEE_KINDS:
            category = FEES
        elif node['kind'] == 'EXPENSE':
            category = category_of (expense.get ('tags'))
        else:
            category = OTHER
        categories[category] += cents
        if node['kind'] == 'EXPENSE':
            expenses.append ({
                'date': node['createdAt'][:10],
                'description': (expense.get ('description') or node.get ('description') or '').strip (),
                'category': category,
                'amount': cents,
                'url': '%s/%s/expenses/%s' % (SITE, slug, expense['legacyId']) if expense.get ('legacyId') else '%s/%s/transactions' % (SITE, slug),
            })
    total_in = sum (m['in'] for m in months.values ())
    total_out = sum (m['out'] for m in months.values ())
    last = generated_at[:7]
    keys = months_between (min (months) if months else last, last)
    result = {
        'version': 1,
        'generatedAt': generated_at,
        'sample': sample,
        'source': {'name': 'Open Collective', 'url': '%s/%s' % (SITE, slug)},
        'currency': account.get ('currency') or 'USD',
        'totals': {'in': total_in, 'out': total_out, 'balance': total_in - total_out},
        'months': [{'month': key, 'in': months[key]['in'], 'out': months[key]['out']} for key in keys],
        'categories': [{'name': name, 'out': cents} for name, cents in sorted (categories.items (), key=lambda item: (-item[1], item[0]))],
        'expenses': list (reversed (expenses))[:EXPENSES_SHOWN],
        'supporters': {
            'count': len (contributors),
            'named': [{'name': names[slug_], 'url': '%s/%s' % (SITE, slug_)}
                      for slug_, _ in sorted (given.items (), key=lambda item: (-item[1], names[item[0]].lower ()))][:NAMED_SHOWN],
        },
    }
    if sample:
        # Made-up figures link nowhere: an Open Collective address could be someone else's.
        result['source']['url'] = ''
        for item in result['expenses'] + result['supporters']['named']:
            item['url'] = ''
    return result


def post (query, variables, token=None):
    body = json.dumps ({'query': query, 'variables': variables}).encode ()
    headers = {'Content-Type': 'application/json', 'User-Agent': 'tapir-site-data'}
    if token:
        headers['Personal-Token'] = token
    request = urllib.request.Request (API, data=body, headers=headers)
    with urllib.request.urlopen (request, timeout=60) as response:
        answer = json.load (response)
    if answer.get ('errors'):
        raise RuntimeError ('; '.join (error.get ('message', '?') for error in answer['errors']))
    return answer['data']


def fetch (slug, token=None, page=1000):
    """The collective's account and every transaction of its ledger."""
    account, nodes, offset = None, [], 0
    while True:
        data = post (QUERY, {'slug': slug, 'limit': page, 'offset': offset}, token)
        if not data.get ('account'):
            raise RuntimeError ('There is no Open Collective account ' + slug)
        account = data['account']
        batch = data['transactions']
        nodes.extend (batch['nodes'])
        offset += page
        if offset >= batch['totalCount'] or not batch['nodes']:
            return account, nodes


def sample_transactions (end):
    """Made-up transactions for the twelve months up to end: a slowly growing number of
    supporters, an AI subscription every month, maintainer time now and then, the domain once a
    year and the host's fees. Seeded, so the sample is the same on every run."""
    rng = random.Random (3141)
    people = [('Example Architects', 'example-architects', 'ORGANIZATION'),
              ('Sample Engineering', 'sample-engineering', 'ORGANIZATION'),
              ('Demo Studio', 'demo-studio', 'ORGANIZATION'),
              ('A. Placeholder', 'a-placeholder', 'INDIVIDUAL'),
              ('B. Example', 'b-example', 'INDIVIDUAL'),
              ('C. Sample', 'c-sample', 'INDIVIDUAL')]
    people += [('Guest', 'guest-%d' % i, 'INDIVIDUAL') for i in range (18)]
    people += [('Incognito', 'incognito-%d' % i, 'INDIVIDUAL') for i in range (9)]
    nodes = []
    year, month = end.year, end.month
    starts = []
    for _ in range (12):
        starts.append ((year, month))
        month -= 1
        if month == 0:
            year, month = year - 1, 12
    for index, (year, month) in enumerate (reversed (starts)):
        last_day = end.day if (year, month) == (end.year, end.month) else 28
        def at (day):
            return '%04d-%02d-%02dT10:00:00Z' % (year, month, min (day, last_day))
        active = people[:8 + index * 2]
        received = 0
        for name, slug, kind in active:
            if rng.random () < 0.75:
                cents = 50000 if kind == 'ORGANIZATION' and rng.random () < 0.3 else rng.choice ((500, 500, 1000, 1500, 2500, 5000))
                received += cents
                nodes.append ({'id': 'c%d' % len (nodes), 'kind': 'CONTRIBUTION', 'type': 'CREDIT', 'createdAt': at (rng.randint (1, 28)),
                               'description': 'Contribution', 'amount': {'valueInCents': cents, 'currency': 'EUR'},
                               'fromAccount': {'name': name, 'slug': slug, 'type': kind}, 'expense': None})
        fee = received // 10
        nodes.append ({'id': 'f%d' % len (nodes), 'kind': 'HOST_FEE', 'type': 'DEBIT', 'createdAt': at (28), 'description': 'Host fee',
                       'amount': {'valueInCents': -fee, 'currency': 'EUR'}, 'fromAccount': None, 'expense': None})
        spent = [('AI subscription for the issue and review bots', ['ai'], 18000)]
        if index % 4 == 3:
            spent.append (('Maintainer time: the update for a new Archicad', ['maintenance'], 40000))
        if index == 3:
            spent.append (('Domain archicad-api.com, one year', ['domain'], 1500))
        for text, tags, cents in spent:
            if (year, month) == (end.year, end.month) and end.day < 3:
                continue
            nodes.append ({'id': 'e%d' % len (nodes), 'kind': 'EXPENSE', 'type': 'DEBIT', 'createdAt': at (3 if tags == ['ai'] else 20),
                           'description': text, 'amount': {'valueInCents': -cents, 'currency': 'EUR'}, 'fromAccount': None,
                           'expense': {'legacyId': 1000 + len (nodes), 'description': text, 'tags': tags}})
    return nodes


def main (argv=None):
    parser = argparse.ArgumentParser (description=__doc__.split ('\n\n')[0])
    parser.add_argument ('--slug', default=os.environ.get ('OPEN_COLLECTIVE_SLUG', ''),
                         help='the collective on Open Collective (default: $OPEN_COLLECTIVE_SLUG)')
    parser.add_argument ('--sample', action='store_true', help='write made-up figures instead')
    parser.add_argument ('--out', required=True)
    args = parser.parse_args (argv)
    moment = now ()
    if args.sample:
        result = summarise ({'name': 'Sample', 'slug': 'sample', 'currency': 'EUR'}, sample_transactions (moment),
                            iso (moment.replace (hour=3, minute=0, second=0)), sample=True)
    else:
        if not args.slug:
            print ('No collective: give --slug or set OPEN_COLLECTIVE_SLUG.', file=sys.stderr)
            return 2
        try:
            account, nodes = fetch (args.slug, os.environ.get ('OPEN_COLLECTIVE_TOKEN'))
        except (urllib.error.URLError, RuntimeError, KeyError, ValueError) as error:
            print ('Open Collective could not be read: %s' % error, file=sys.stderr)
            return 1
        result = summarise (account, nodes, iso (moment))
    os.makedirs (os.path.dirname (os.path.abspath (args.out)), exist_ok=True)
    with open (args.out, 'w', encoding='utf-8') as handle:
        json.dump (result, handle, ensure_ascii=False, indent=1)
        handle.write ('\n')
    print ('Wrote %s: %d months, %d expenses, %d supporters.' % (args.out, len (result['months']), len (result['expenses']), result['supporters']['count']))
    return 0


if __name__ == '__main__':
    sys.exit (main ())
