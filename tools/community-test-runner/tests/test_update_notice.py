"""Tests for the notice that main has a newer runner (runner_update_notice); no network needed."""
from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402


def listing(**files: bytes) -> list[dict]:
    """GitHub's contents listing of the runner's folder on main, for these files."""
    entries = [{"type": "file", "name": name.replace("_py", ".py"), "sha": r.git_blob_sha(data)} for name, data in files.items()]
    return entries + [{"type": "dir", "name": "tests", "sha": "0" * 40},
                      {"type": "file", "name": "README.md", "sha": "0" * 40}]


class UpdateNoticeTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        # <tmp>/repo/tools/community-test-runner, as a ZIP of the repository extracts it
        self.folder = Path(self.tmp.name, "repo", "tools", "community-test-runner")
        self.folder.mkdir(parents=True)
        (self.folder / "a.py").write_bytes(b"print('a')\n")
        (self.folder / "b.py").write_bytes(b"print('b')\n")

    def tearDown(self):
        self.tmp.cleanup()

    def test_blob_sha_is_git_s(self):
        # git hash-object of "hello\n"
        self.assertEqual(r.git_blob_sha(b"hello\n"), "ce013625030ba8dba906f756967f9e9ca394464a")

    def test_windows_line_ends_count_as_the_same_file(self):
        self.assertEqual(r.git_blob_sha(b"a\r\nb\r\n"), r.git_blob_sha(b"a\nb\n"))

    def test_same_files_are_up_to_date(self):
        main = listing(a_py=b"print('a')\n", b_py=b"print('b')\n")
        self.assertEqual(r.outdated_runner_files(main, self.folder), [])

    def test_a_changed_and_a_new_file_are_listed(self):
        main = listing(a_py=b"print('a2')\n", b_py=b"print('b')\n", c_py=b"print('c')\n")
        self.assertEqual(r.outdated_runner_files(main, self.folder), ["a.py", "c.py"])

    def test_a_file_only_here_is_not_news(self):
        main = listing(a_py=b"print('a')\n")
        self.assertEqual(r.outdated_runner_files(main, self.folder), [])

    def test_notice_names_the_files_and_the_page(self):
        main = listing(a_py=b"print('a2')\n", b_py=b"print('b')\n")
        with mock.patch.object(r.GitHub, "_request", return_value=main), mock.patch.object(r, "get_token", return_value=""):
            notice = r.runner_update_notice({}, self.folder)
        self.assertIn("a.py", notice)
        self.assertIn(r.UPDATE_PAGE, notice)

    def test_no_notice_when_up_to_date(self):
        main = listing(a_py=b"print('a')\n", b_py=b"print('b')\n")
        with mock.patch.object(r.GitHub, "_request", return_value=main), mock.patch.object(r, "get_token", return_value=""):
            self.assertIsNone(r.runner_update_notice({}, self.folder))

    def test_no_notice_in_a_git_checkout(self):
        Path(self.tmp.name, "repo", ".git").mkdir()
        with mock.patch.object(r.GitHub, "_request") as request:
            self.assertIsNone(r.runner_update_notice({}, self.folder))
        request.assert_not_called()

    def test_no_notice_when_github_cannot_be_asked(self):
        for error in (OSError("offline"), RuntimeError("GitHub's request limit is used up"), ValueError("not JSON")):
            with self.subTest(error=error), mock.patch.object(r.GitHub, "_request", side_effect=error), \
                    mock.patch.object(r, "get_token", return_value=""):
                self.assertIsNone(r.runner_update_notice({}, self.folder))


if __name__ == "__main__":
    unittest.main()
