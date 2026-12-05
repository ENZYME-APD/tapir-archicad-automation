"""Tests of tools/generate_funds_data.py: how an Open Collective ledger becomes funds.json."""

import datetime
import os
import sys
import unittest

sys.path.insert (0, os.path.join (os.path.dirname (os.path.abspath (__file__)), '..'))

import generate_funds_data as funds  # noqa: E402

ACCOUNT = {'name': 'Tapir', 'slug': 'tapir-test', 'currency': 'EUR'}


def credit (when, cents, slug, name='Someone', kind='CONTRIBUTION'):
    return {'id': when + slug, 'kind': kind, 'type': 'CREDIT', 'createdAt': when, 'description': '',
            'amount': {'valueInCents': cents, 'currency': 'EUR'},
            'fromAccount': {'name': name, 'slug': slug, 'type': 'INDIVIDUAL'}, 'expense': None}


def debit (when, cents, kind='EXPENSE', tags=None, legacy=None, text='Paid'):
    return {'id': when + kind, 'kind': kind, 'type': 'DEBIT', 'createdAt': when, 'description': text,
            'amount': {'valueInCents': -cents, 'currency': 'EUR'}, 'fromAccount': None,
            'expense': {'legacyId': legacy, 'description': text, 'tags': tags or []} if kind == 'EXPENSE' else None}


class Summarise (unittest.TestCase):

    def setUp (self):
        self.ledger = [
            credit ('2026-01-05T10:00:00Z', 5000, 'ana', 'Ana'),
            credit ('2026-01-09T10:00:00Z', 2500, 'guest-12', 'Guest'),
            credit ('2026-03-02T10:00:00Z', 50000, 'firm', 'A Firm'),
            credit ('2026-03-04T10:00:00Z', 1000, 'ana', 'Ana'),
            credit ('2026-03-05T10:00:00Z', 700, 'incognito-x', 'Incognito'),
            debit ('2026-03-28T10:00:00Z', 5000, kind='HOST_FEE'),
            debit ('2026-01-20T10:00:00Z', 19000, tags=['AI'], legacy=11, text='Claude subscription'),
            debit ('2026-03-21T10:00:00Z', 1500, tags=['domain'], legacy=12, text='Domain'),
            debit ('2026-03-22T10:00:00Z', 900, tags=['stickers'], legacy=13, text='Stickers'),
        ]
        self.result = funds.summarise (ACCOUNT, self.ledger, '2026-04-10T03:00:00Z')

    def test_totals_and_balance (self):
        self.assertEqual (self.result['totals'], {'in': 59200, 'out': 26400, 'balance': 32800})
        self.assertEqual (self.result['currency'], 'EUR')
        self.assertFalse (self.result['sample'])

    def test_every_month_up_to_now_even_empty_ones (self):
        self.assertEqual ([m['month'] for m in self.result['months']], ['2026-01', '2026-02', '2026-03', '2026-04'])
        self.assertEqual (self.result['months'][1], {'month': '2026-02', 'in': 0, 'out': 0})
        self.assertEqual (self.result['months'][0], {'month': '2026-01', 'in': 7500, 'out': 19000})

    def test_categories_from_tags_and_fees_largest_first (self):
        self.assertEqual (self.result['categories'], [
            {'name': 'AI subscription', 'out': 19000}, {'name': 'Fees', 'out': 5000},
            {'name': 'Website and domain', 'out': 1500}, {'name': 'Other', 'out': 900}])

    def test_expenses_newest_first_linked_to_their_receipt (self):
        first = self.result['expenses'][0]
        self.assertEqual (first['description'], 'Stickers')
        self.assertEqual (first['url'], 'https://opencollective.com/tapir-test/expenses/13')
        self.assertEqual (len (self.result['expenses']), 3)  # the host fee is not an expense

    def test_supporters_counted_once_named_only_when_they_chose (self):
        supporters = self.result['supporters']
        self.assertEqual (supporters['count'], 4)
        self.assertEqual ([n['name'] for n in supporters['named']], ['A Firm', 'Ana'])
        self.assertNotIn ('amount', supporters['named'][0])

    def test_refunds_cancel_out (self):
        refunded = dict (credit ('2026-03-10T10:00:00Z', 4000, 'bob', 'Bob'), isRefunded=True)
        refund = dict (debit ('2026-03-12T10:00:00Z', 4000, kind='CONTRIBUTION'), isRefund=True)
        unpaid = dict (debit ('2026-03-15T10:00:00Z', 3000, tags=['AI'], legacy=14, text='Paid twice'), isRefunded=True)
        returned = dict (credit ('2026-03-16T10:00:00Z', 3000, '', kind='EXPENSE'), isRefund=True)
        result = funds.summarise (ACCOUNT, self.ledger + [refunded, refund, unpaid, returned], '2026-04-10T03:00:00Z')
        self.assertEqual (result['totals'], self.result['totals'])
        self.assertEqual (result['categories'], self.result['categories'])
        self.assertEqual (result['expenses'], self.result['expenses'])
        self.assertEqual (result['supporters'], self.result['supporters'])

    def test_empty_ledger (self):
        result = funds.summarise (ACCOUNT, [], '2026-04-10T03:00:00Z')
        self.assertEqual (result['months'], [{'month': '2026-04', 'in': 0, 'out': 0}])
        self.assertEqual (result['totals']['balance'], 0)


class Sample (unittest.TestCase):

    def test_sample_is_marked_and_links_nowhere (self):
        end = datetime.datetime (2026, 12, 5, tzinfo=datetime.timezone.utc)
        result = funds.summarise ({'name': 'Sample', 'slug': 'sample', 'currency': 'EUR'},
                                  funds.sample_transactions (end), '2026-12-05T03:00:00Z', sample=True)
        self.assertTrue (result['sample'])
        self.assertEqual (len (result['months']), 12)
        self.assertGreater (result['totals']['balance'], 0)
        self.assertEqual (result['source']['url'], '')
        self.assertTrue (all (not item['url'] for item in result['expenses'] + result['supporters']['named']))


if __name__ == '__main__':
    unittest.main ()
