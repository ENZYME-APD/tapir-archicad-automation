"""Tests for the result comment: it must fit in one GitHub comment (65536 characters), or nothing is
posted at all, as on #3230 (22 check files, 600 rows, about 190,000 characters)."""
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
    def test_a_small_report_is_posted_whole(self):
        small = rows(2, 5)
        self.assertEqual(r.comment_body(small, "26 INT", "2.0.3", "abc1234def"), r.report(small, "26 INT", "2.0.3", "abc1234def"))

    def test_a_large_report_fits_and_keeps_its_first_line_and_every_failure(self):
        large = rows(22, 30, failing=7)
        full = r.report(large, "26 INT", "2.0.3", "abc1234def")
        self.assertGreater(len(full), 65536)
        body = r.comment_body(large, "26 INT", "2.0.3", "abc1234def")
        self.assertLessEqual(len(body), r.COMMENT_LIMIT)
        # already_reported and the window's "last" column read the first line
        self.assertEqual(body.splitlines()[0], full.splitlines()[0])
        self.assertTrue(body.startswith(r.RESULT_MARKER + " AC26 INT FAIL "))
        failures = body.split("**Failures**", 1)[1]
        for i in range(7):  # every failure in full, the passing rows left out
            self.assertIn(f"| step {i} | `executionResults[0].success` |", failures)
        self.assertNotIn("| step 7 |", failures)
        self.assertIn("| **7** |", body)  # the first check's failed count
        self.assertNotIn("| pass |", body)

    def test_too_many_failures_are_cut_with_a_count(self):
        body = r.comment_body(rows(40, 30, failing=1200), "26", "2.0.3", "abc1234def")
        self.assertLessEqual(len(body), r.COMMENT_LIMIT)
        self.assertRegex(body, r"\.\.\. and \d+ more failures, left out to fit in one comment\.")


class CommentErrorTest(unittest.TestCase):
    def test_githubs_reason_is_in_the_error(self):
        error = urllib.error.HTTPError("u", 422, "Unprocessable Entity", {}, io.BytesIO(b'{"message":"Body is too long"}'))
        with mock.patch.object(r.GitHub, "_request", side_effect=error), self.assertRaises(RuntimeError) as raised:
            r.GitHub("o/r", "t").comment(3230, "x")
        self.assertIn("422", str(raised.exception))
        self.assertIn("Body is too long", str(raised.exception))


if __name__ == "__main__":
    unittest.main()
