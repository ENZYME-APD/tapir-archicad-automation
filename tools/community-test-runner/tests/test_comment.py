"""Tests for the result comment: its first line, the counts and only the failures, grouped by check, and
it must fit in one GitHub comment (65536 characters), or nothing is posted at all, as on #3230 (22 check
files, 600 rows, about 190,000 characters)."""
from __future__ import annotations

import io
import sys
import unittest
import urllib.error
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402


def rows(checks: int, per_check: int, failing: int = 0) -> list[dict]:
    out = []
    for c in range(checks):
        name = f"check {c}: a long title that names the command and the issue it guards, as checks do (#1234)"
        for i in range(per_check):
            ok = False if c * per_check + i < failing else (None if i == 0 else True)
            out.append({"check": name, "step": f"step {i}", "what": "executionResults[0].success",
                        "ok": ok, "detail": "true (want == true) " + "x" * 60})
    return out


class CommentBodyTest(unittest.TestCase):
    def test_a_pass_is_its_first_line_and_the_counts(self):
        small = rows(2, 5)
        body = r.comment_body(small, "26 INT", "2.0.3", "abc1234def")
        # already_reported, archicad_test_status.yml and the window's "last" column read the first line
        self.assertEqual(body.splitlines()[0], r.report(small, "26 INT", "2.0.3", "abc1234def").splitlines()[0])
        self.assertIn("2 checks, 8 of 8 rows passed, 2 skipped.", body)
        self.assertNotIn("| step", body)
        self.assertLess(len(body), 500)

    def test_only_the_failures_are_posted_grouped_by_check(self):
        some = rows(3, 5, failing=7)  # check 0: steps 0-4 fail, check 1: steps 0-1 fail
        for row in some:
            row["file"] = "c.json"
        body = r.comment_body(some, "26 INT", "2.0.3", "abc1234def")
        self.assertTrue(body.startswith(r.RESULT_MARKER + " AC26 INT FAIL "))
        self.assertIn("3 checks, 7 of 14 rows passed, 1 skipped; 2 checks with failures:", body)
        self.assertEqual(body.count("| step | expectation | detail |"), 2)
        self.assertEqual(body.count("**check 0: a long title"), 1)  # the check's name once, not on every row
        self.assertIn("(`c.json`)", body)
        for i in range(5):
            self.assertIn(f"| step {i} | `executionResults[0].success` |", body)
        self.assertNotIn("check 2:", body)  # a check that passed is only counted
        self.assertNotIn("| pass |", body)

    def test_a_large_report_fits_and_keeps_its_first_line_and_every_failure(self):
        large = rows(22, 30, failing=7)
        full = r.report(large, "26 INT", "2.0.3", "abc1234def")
        self.assertGreater(len(full), 65536)
        body = r.comment_body(large, "26 INT", "2.0.3", "abc1234def")
        self.assertLessEqual(len(body), r.COMMENT_LIMIT)
        self.assertEqual(body.splitlines()[0], full.splitlines()[0])
        for i in range(7):
            self.assertIn(f"| step {i} | `executionResults[0].success` |", body)
        self.assertNotIn("| step 7 |", body)

    def test_too_many_failures_are_cut_with_a_count(self):
        body = r.comment_body(rows(40, 30, failing=1200), "26", "2.0.3", "abc1234def")
        self.assertLessEqual(len(body), r.COMMENT_LIMIT)
        self.assertRegex(body, r"\.\.\. and \d+ more failures, left out to fit in one comment\.")


class ChecksRunTest(unittest.TestCase):
    """A result names the check files it ran, so a pull request's result says whether its own checks or
    every check ran, and which of them passed (a passing check used to be only counted)."""

    def test_each_check_file_with_its_rows_passed(self):
        some = rows(3, 5, failing=2)
        for row in some:
            row["file"] = f"check_{row['check'][6]}.json"
        some.append({"check": "old", "step": "-", "what": "minArchicad", "ok": None, "file": "old.json",
                     "detail": "skipped: needs Archicad 29, running 28"})
        body = r.comment_body(some, "28", "2.0.3", "abc1234def")
        self.assertIn("The 4 check files it ran:", body)
        self.assertIn("- `check_0.json`: 3 of 5 rows passed", body)
        self.assertIn("- `check_1.json`: 4 of 4 rows passed", body)
        self.assertIn("- `old.json`: skipped (needs Archicad 29, running 28)", body)
        self.assertNotIn("<details>", body)
        self.assertTrue(body.splitlines()[-1].startswith("<sub>Posted by"))

    def test_many_are_collapsed_and_a_list_too_long_is_cut(self):
        many = rows(40, 3)
        for row in many:
            row["file"] = row["check"].split(":")[0].replace(" ", "_") + ".json"
        body = r.comment_body(many, "28", "2.0.3", "abc1234def")
        self.assertIn("<details><summary>The 40 check files it ran</summary>", body)
        self.assertEqual(sum(1 for line in body.splitlines() if line.startswith("- `")), 40)
        short = r.comment_body(many, "28", "2.0.3", "abc1234def", limit=1500)
        self.assertLessEqual(len(short), 1500)
        self.assertRegex(short, r"- \.\.\. and \d+ more\n")

    def test_the_baseline_reads_no_failure_from_the_list(self):
        sys.path.insert(0, str(HERE.parents[1]))
        import baseline_failures
        some = rows(2, 3, failing=1)
        for row in some:
            row["file"] = f"check_{row['check'][6]}.json"
        parsed = baseline_failures.Parse({"user": {"login": "t"}, "created_at": "",
                                          "body": r.comment_body(some, "28", "2.0.3", "abc1234def")})
        self.assertEqual(list(parsed["failures"]), ["check_0.json"])
        self.assertEqual(len(parsed["failures"]["check_0.json"]["rows"]), 1)


class CommentErrorTest(unittest.TestCase):
    def test_githubs_reason_is_in_the_error(self):
        error = urllib.error.HTTPError("u", 422, "Unprocessable Entity", {}, io.BytesIO(b'{"message":"Body is too long"}'))
        with mock.patch.object(r.GitHub, "_request", side_effect=error), self.assertRaises(RuntimeError) as raised:
            r.GitHub("o/r", "t").comment(3230, "x")
        self.assertIn("422", str(raised.exception))
        self.assertIn("Body is too long", str(raised.exception))


if __name__ == "__main__":
    unittest.main()
