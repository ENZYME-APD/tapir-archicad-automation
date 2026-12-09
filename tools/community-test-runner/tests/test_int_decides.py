"""The international Archicad decides: an INT runner still tests a commit that failed only in another
language's Archicad, as a trusted INT pass replaces that failure (archicad_test_status.yml)."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import tapir_test_runner as r  # noqa: E402

STATUSES = {"statuses": [
    {"context": "archicad-test/AC30", "state": "failure", "description": "FAIL 3/5 GER, tested by a, version 1 of 2, trusted tester"},
    {"context": "archicad-test/AC29", "state": "failure", "description": "FAIL 1/5, tested by b, trusted tester"},
    {"context": "archicad-test/AC28", "state": "failure", "description": "FAIL 1/5 INT, tested by c"},
    {"context": "archicad-test/AC27", "state": "success", "description": "PASS 5/5 GER, tested by a"},
]}


class FailedTestsTest(unittest.TestCase):
    def test_an_int_archicad_leaves_out_the_failures_of_other_languages(self):
        gh = r.GitHub("o/r", "t")
        with mock.patch.object(r.GitHub, "_request", return_value=STATUSES):
            self.assertEqual(gh.failed_tests("abc"), ["AC28", "AC29", "AC30"])
            self.assertEqual(gh.failed_tests("abc", "GER"), ["AC28", "AC29", "AC30"])
            # an older status without a language, and an INT failure, still count
            self.assertEqual(gh.failed_tests("abc", "INT"), ["AC28", "AC29"])

    def test_other_language_failure(self):
        self.assertTrue(r.other_language_failure("FAIL 3/5 GER, tested by a"))
        self.assertFalse(r.other_language_failure("FAIL 3/5 INT, tested by a"))
        self.assertFalse(r.other_language_failure("FAIL 3/5, tested by a"))
        self.assertFalse(r.other_language_failure("PASS 5/5 GER, tested by a"))
        self.assertFalse(r.other_language_failure(None))

    def test_failed_already_asks_for_the_int_view_only_in_int(self):
        gh = mock.Mock()
        gh.failed_tests.return_value = []
        r.failed_already(gh, "abc", "GER")
        gh.failed_tests.assert_called_with("abc")
        r.failed_already(gh, "abc", "")
        gh.failed_tests.assert_called_with("abc")
        r.failed_already(gh, "abc", "int")
        gh.failed_tests.assert_called_with("abc", "INT")


class LanguageMemoryTest(unittest.TestCase):
    def setUp(self):
        self.state = tempfile.TemporaryDirectory()
        self.patch = mock.patch.object(r.host, "state_dir", return_value=Path(self.state.name))
        self.patch.start()

    def tearDown(self):
        self.patch.stop()
        self.state.cleanup()

    def test_the_language_of_each_version_is_remembered(self):
        self.assertEqual(r.known_language("30"), "")
        r.remember_language("30 INT")
        r.remember_language("29 GER")
        r.remember_language("28")  # no language: nothing to remember
        self.assertEqual(r.known_language("30"), "INT")
        self.assertEqual(r.known_language("29"), "GER")
        self.assertEqual(r.known_language("28"), "")
        r.remember_language("30 GER")  # another Archicad installed in its place
        self.assertEqual(r.known_language("30"), "GER")

    def test_an_unreadable_file_is_no_language(self):
        r.language_file().write_text("[1, 2]", encoding="utf-8")
        self.assertEqual(r.known_language("30"), "")
        r.remember_language("30 INT")
        self.assertEqual(r.known_language("30"), "INT")


if __name__ == "__main__":
    unittest.main()
