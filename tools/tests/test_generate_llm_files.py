"""Tests of how tools/generate_llm_files.py splits a command group too large to read in one go."""

import pathlib
import sys
import unittest

sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parents[1]))

import generate_llm_files as g


def commands (*sizes):
    return [{'name': f'C{i}', 'size': size} for i, size in enumerate (sizes)]


def render (cs):
    """A made-up file pair: its size is the sum of its commands' sizes."""
    text = 'x' * sum (c['size'] for c in cs)
    return text, text


def names (parts):
    return [[c['name'] for c in part] for part in parts]


class SplitIntoParts (unittest.TestCase):

    def test_a_small_group_stays_one_part (self):
        self.assertEqual (names (g.split_into_parts (commands (10, 20, 30), render)), [['C0', 'C1', 'C2']])

    def test_parts_keep_the_order_and_stay_under_the_limit (self):
        third = g.PART_LIMIT // 3
        parts = g.split_into_parts (commands (*[third] * 5), render)
        self.assertEqual (names (parts), [['C0', 'C1'], ['C2', 'C3'], ['C4']])
        self.assertTrue (all (g.size_of (render (p)) <= g.PART_LIMIT for p in parts))

    def test_a_command_larger_than_the_limit_gets_a_part_of_its_own (self):
        parts = g.split_into_parts (commands (100, g.PART_LIMIT * 3, 100), render)
        self.assertEqual (names (parts), [['C0'], ['C1'], ['C2']])

    def test_size_is_counted_in_utf8_bytes (self):
        self.assertEqual (g.size_of (('é', 'ab')), 2)


if __name__ == '__main__':
    unittest.main ()
