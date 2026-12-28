"""Tests for the runner's own version: the window, --version and every posted result name it."""
from __future__ import annotations

import contextlib
import io
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402


class VersionTest(unittest.TestCase):
    def setUp(self):
        r._version.clear()

    def tearDown(self):
        r._version.clear()

    def test_the_zips_version_file_is_read(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp, "VERSION")
            path.write_text("2026-12-02 (98019b9)\n", encoding="utf-8")
            with mock.patch.object(r, "VERSION_FILE", path):
                self.assertEqual(r.runner_version(), "2026-12-02 (98019b9)")

    def test_a_checkout_reads_git(self):
        with mock.patch.object(r, "VERSION_FILE", Path(r.__file__).with_name("VERSION-not-there")):
            self.assertRegex(r.runner_version(), r"^\d{4}-\d{2}-\d{2} \([0-9a-f]{7}\)$")

    def test_without_both_it_is_unknown(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(r, "VERSION_FILE", Path(tmp, "VERSION")):
            self.assertEqual(r.runner_version(), "unknown")  # a folder without git history

    def test_every_posted_result_names_it(self):
        r._version.append("2026-12-02 (98019b9)")
        rows = [{"check": "c", "step": "s", "what": "w", "ok": True, "detail": "d"}]
        self.assertIn("community test runner 2026-12-02 (98019b9)", r.report(rows, "26", "2.0.3", "abc1234"))
        big = rows * 2000
        self.assertIn("community test runner 2026-12-02 (98019b9)", r.comment_body(big, "26", "2.0.3", "abc1234"))

    def test_version_option(self):
        r._version.append("2026-12-02 (98019b9)")
        out = io.StringIO()
        with contextlib.redirect_stdout(out), self.assertRaises(SystemExit):
            r.main(["--version"])
        self.assertEqual(out.getvalue().strip(), "Tapir community test runner 2026-12-02 (98019b9)")


if __name__ == "__main__":
    unittest.main()
