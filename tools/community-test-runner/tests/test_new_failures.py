"""A result tells the failures new with the change from those main has too in the same Archicad (#4003): the
runner keeps main's failing rows from its baseline per Archicad version and language, and a pull request's
result there lists its new failures first and counts them on its first line ("new 2"), which
archicad_test_status.yml reads: a new failure in German Archicad is the change's, one main has there too is not."""
from __future__ import annotations

import json
import sys
import tempfile
import time
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402


def row(check: str, step: str, ok, file: str = "") -> dict:
    return {"check": check, "file": file or f"{check}.json", "step": step, "what": "executionResults[0].success",
            "ok": ok, "detail": "false (want == true)"}


ROWS = [row("library", "by name", False), row("library", "search", False), row("zoom", "story", False),
        row("zoom", "zoom", True), row("own", "the new key", False)]
MAIN = {("library.json", "by name", "executionResults[0].success"),
        ("library.json", "search", "executionResults[0].success"),
        ("zoom.json", "story", "executionResults[0].success")}


class CommentTest(unittest.TestCase):
    def test_without_main_s_failures_the_result_is_as_before(self):
        body = r.comment_body(ROWS, "30 GER", "2.2.1", "abc1234def")
        self.assertEqual(body.splitlines()[0], "tapir-test: AC30 GER FAIL 1/5 build abc1234 tapir 2.2.1")
        self.assertNotIn("### ", body)

    def test_new_failures_first_and_counted_on_the_first_line(self):
        body = r.comment_body(ROWS, "30 GER", "2.2.1", "abc1234def", place=(1, 2), known=MAIN)
        self.assertEqual(body.splitlines()[0],
                         "tapir-test: AC30 GER FAIL 1/5 build abc1234 tapir 2.2.1 new 1 (1 of 2 versions)")
        new = body.index("### New with this change (1)")
        old = body.index("### Fails on main too in Archicad 30 GER (3): not this change")
        self.assertLess(new, body.index("**own**"))
        self.assertLess(body.index("**own**"), old)
        self.assertLess(old, body.index("**library**"))

    def test_only_main_s_failures_count_none_new(self):
        body = r.comment_body(ROWS[:4], "30 GER", "2.2.1", "abc1234def", known=MAIN)
        self.assertTrue(body.splitlines()[0].endswith(" new 0"))
        self.assertNotIn("### New with this change", body)

    def test_a_pass_says_nothing_new(self):
        passed = [row("zoom", "zoom", True)]
        self.assertEqual(r.comment_body(passed, "30 GER", "2.2.1", "abc1234def", known=MAIN).splitlines()[0],
                         "tapir-test: AC30 GER PASS 1/1 build abc1234 tapir 2.2.1")

    def test_the_status_workflow_still_reads_the_first_line(self):
        first = r.comment_body(ROWS, "30 GER", "2.2.1", "abc1234def", place=(2, 2), known=MAIN).splitlines()[0]
        status = r"^tapir-test: AC([0-9]{2}) ([A-Za-z_-]{2,8} )?(PASS|FAIL) ([0-9]+)/([0-9]+) build ([0-9a-f]{7,40}) "
        import re
        self.assertRegex(first, status)
        self.assertRegex(first, r"\(([0-9]+) of ([0-9]+) versions\)$")
        self.assertEqual(re.search(r" tapir \S+ new ([0-9]+)", first).group(1), "1")


class BaselineTest(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()

    def test_main_s_failures_are_kept_per_archicad_and_language(self):
        r.remember_baseline("30 GER", "f00ba12", ROWS[:4])
        self.assertEqual(r.known_failures("30 GER"), MAIN)
        self.assertIsNone(r.known_failures("30 INT"))
        self.assertEqual(r.baseline_file("30 GER").name, "baseline-AC30-GER.json")

    def test_an_old_baseline_is_not_used(self):
        r.remember_baseline("30 GER", "f00ba12", ROWS[:4])
        path = r.baseline_file("30 GER")
        data = json.loads(path.read_text(encoding="utf-8"))
        data["time"] = time.time() - (r.BASELINE_KEEP_HOURS + 1) * 3600
        path.write_text(json.dumps(data), encoding="utf-8")
        self.assertIsNone(r.known_failures("30 GER"))

    def test_a_broken_file_is_no_baseline(self):
        r.baseline_file("29").write_text("{", encoding="utf-8")
        self.assertIsNone(r.known_failures("29"))


if __name__ == "__main__":
    unittest.main()
