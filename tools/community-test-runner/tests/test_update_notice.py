"""Tests for the notice that main has a newer runner (runner_update_notice); no network needed."""
from __future__ import annotations

import hashlib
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

    def test_a_binary_file_keeps_its_line_ends(self):
        # A PNG starts with \r\n and holds NUL bytes; git stores it as it is, so tapir_icon.png never
        # matched GitHub's id and stopped every update.
        png = b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR"
        self.assertEqual(r.git_blob_sha(png), hashlib.sha1(b"blob %d\0" % len(png) + png).hexdigest())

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


class UpdateRunnerTest(unittest.TestCase):
    """The window's 'Update the runner': only changed files, each checked before anything is written."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.folder = Path(self.tmp.name, "repo", "tools", "community-test-runner")
        self.folder.mkdir(parents=True)
        (self.folder / "a.py").write_bytes(b"print('a')\n")
        (self.folder / "b.py").write_bytes(b"print('b')\n")
        self.main = {"a.py": b"print('a2')\n", "b.py": b"print('b')\n", "c.py": b"print('c')\n"}

    def tearDown(self):
        self.tmp.cleanup()

    def github(self, served: dict[str, bytes]):
        listing = [{"type": "file", "name": n, "sha": r.git_blob_sha(d), "download_url": f"https://raw/{n}"}
                   for n, d in self.main.items()] + [{"type": "dir", "name": "tests", "sha": "0" * 40}]
        commits = [{"sha": "abcdef1234567", "commit": {"committer": {"date": "2026-12-02T10:00:00Z"}}}]

        def request(_self, url, data=None, raw=False):
            if raw:
                return served[url.rsplit("/", 1)[1]]
            return listing if url.startswith("contents/") else commits
        return mock.patch.object(r.GitHub, "_request", request)

    def test_writes_only_the_changed_files_and_the_version(self):
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""):
            self.assertEqual(r.update_runner({}, self.folder), ["a.py", "c.py"])
        self.assertEqual((self.folder / "a.py").read_bytes(), b"print('a2')\n")
        self.assertEqual((self.folder / "c.py").read_bytes(), b"print('c')\n")
        self.assertEqual((self.folder / "VERSION").read_text(encoding="utf-8").strip(), "2026-12-02 (abcdef1)")
        self.assertEqual(sorted(p.name for p in self.folder.iterdir()), ["VERSION", "a.py", "b.py", "c.py"])

    def test_a_broken_download_changes_nothing(self):
        with self.github(dict(self.main, **{"c.py": b"print('tampered')\n"})), mock.patch.object(r, "get_token", return_value=""), \
                self.assertRaisesRegex(RuntimeError, "c.py did not arrive intact; nothing was changed"):
            r.update_runner({}, self.folder)
        self.assertEqual((self.folder / "a.py").read_bytes(), b"print('a')\n")
        self.assertFalse((self.folder / "c.py").exists())

    def test_up_to_date_writes_nothing(self):
        self.main = {"a.py": b"print('a')\n", "b.py": b"print('b')\n"}
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""):
            self.assertEqual(r.update_runner({}, self.folder), [])
        self.assertFalse((self.folder / "VERSION").exists())

    def test_a_git_checkout_is_left_to_git(self):
        Path(self.tmp.name, "repo", ".git").mkdir()
        with mock.patch.object(r.GitHub, "_request") as request, self.assertRaisesRegex(RuntimeError, "git pull"):
            r.update_runner({}, self.folder)
        request.assert_not_called()


class SelfUpdateTest(UpdateRunnerTest):
    """The runner updates itself between tests (#3774: testers left their window open for days and
    never saw the button), unless "autoUpdate" is false or it is a git checkout."""

    def tearDown(self):
        r._outdated.clear()
        super().tearDown()

    def test_on_by_default_off_by_the_configuration_and_in_a_git_checkout(self):
        self.assertTrue(r.auto_update_on({}, self.folder))
        self.assertFalse(r.auto_update_on({"autoUpdate": False}, self.folder))
        Path(self.tmp.name, "repo", ".git").mkdir()
        self.assertFalse(r.auto_update_on({}, self.folder))

    def test_a_file_that_does_not_compile_changes_nothing(self):
        self.main["c.py"] = b"def broken(:\n"
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""), \
                self.assertRaisesRegex(RuntimeError, "c.py does not compile"):
            r.update_runner({}, self.folder)
        self.assertEqual((self.folder / "a.py").read_bytes(), b"print('a')\n")

    def test_poll_updates_and_hands_over_to_a_new_runner(self):
        # Windows: waits for the new runner, so the scheduled task sees one run.
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""), mock.patch.object(r, "MACOS", False), \
                mock.patch.object(r.subprocess, "call", return_value=0) as call, self.assertRaises(SystemExit):
            r.update_and_restart({}, ["poll", "--config", "c.json"], lambda text: None, self.folder)
        self.assertEqual(call.call_args.args[0][-3:], ["poll", "--config", "c.json"])
        self.assertEqual((self.folder / "a.py").read_bytes(), b"print('a2')\n")

    def test_poll_on_macos_becomes_the_new_runner(self):
        # No chain of waiting processes, one per update (review of #3781).
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""), mock.patch.object(r, "MACOS", True), \
                mock.patch.object(r.os, "execv") as execv, \
                mock.patch.object(r.subprocess, "call") as call:
            r.update_and_restart({}, ["poll"], lambda text: None, self.folder)
        self.assertEqual(execv.call_args.args[1][-1], "poll")
        call.assert_not_called()

    def test_poll_without_autoupdate_or_news_stays(self):
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""), \
                mock.patch.object(r.subprocess, "call") as call:
            r.update_and_restart({"autoUpdate": False}, ["poll"], lambda text: None, self.folder)
        call.assert_not_called()
        self.main = {"a.py": b"print('a')\n", "b.py": b"print('b')\n"}
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""), \
                mock.patch.object(r.subprocess, "call") as call:
            r.update_and_restart({}, ["poll"], lambda text: None, self.folder)
        call.assert_not_called()

    def test_a_failed_update_tests_on_and_says_so(self):
        said = []
        self.main["c.py"] = b"def broken(:\n"
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""), \
                mock.patch.object(r.subprocess, "call") as call:
            r.update_and_restart({}, ["poll"], said.append, self.folder)
        call.assert_not_called()
        self.assertIn("testing on with this one", said[0])

    def test_a_result_says_when_its_runner_is_behind(self):
        self.assertNotIn("newer runner", r.posted_by())
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""):
            r.runner_update_notice({}, self.folder)
        self.assertIn("A newer runner is on GitHub (a.py, c.py changed)", r.posted_by())
        with self.github(self.main), mock.patch.object(r, "get_token", return_value=""):
            r.update_runner({}, self.folder)
        self.assertNotIn("newer runner", r.posted_by())



class SkillRefreshTest(unittest.TestCase):
    """The Claude Code skill setup copied to ~/.claude/skills follows main's, as update_runner replaces only
    the runner folder's own files: an assistant kept the rules of the day setup ran."""

    OLD, NEW = b"old rules\n", b"new rules: let the runner post\n"

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.folder = Path(self.tmp.name, "repo", "tools", "community-test-runner")
        (self.folder / "claude-skill" / "tapir-pr-test").mkdir(parents=True)
        (self.folder / r.SKILL_PATH).write_bytes(self.OLD)
        self.installed = Path(self.tmp.name, "home", ".claude", "skills", "tapir-pr-test", "SKILL.md")
        self.installed.parent.mkdir(parents=True)
        self.installed.write_bytes(self.OLD)

    def tearDown(self):
        self.tmp.cleanup()

    def github(self, served: bytes, sha: bytes | None = None):
        entry = {"type": "file", "sha": r.git_blob_sha(self.NEW if sha is None else sha), "download_url": "https://raw/SKILL.md"}
        asked = []

        def request(_self, url, data=None, raw=False):
            asked.append(url)
            return served if raw else entry
        return mock.patch.object(r.GitHub, "_request", request), asked

    def refresh(self, served=None, sha=None, cfg=None):
        patch, asked = self.github(self.NEW if served is None else served, sha)
        with patch, mock.patch.object(r, "get_token", return_value=""):
            changed = r.refresh_skill(cfg or {}, self.folder, self.installed)
        return changed, asked

    def test_both_copies_get_main_s_skill(self):
        changed, asked = self.refresh()
        self.assertTrue(changed)
        self.assertEqual(asked[0], f"contents/{r.RUNNER_FOLDER}/{r.SKILL_PATH}?ref=main")
        self.assertEqual(self.installed.read_bytes(), self.NEW)
        self.assertEqual((self.folder / r.SKILL_PATH).read_bytes(), self.NEW)

    def test_up_to_date_downloads_nothing(self):
        self.installed.write_bytes(self.NEW)
        (self.folder / r.SKILL_PATH).write_bytes(self.NEW)
        changed, asked = self.refresh()
        self.assertFalse(changed)
        self.assertEqual(len(asked), 1)

    def test_a_skill_never_installed_is_not_installed(self):
        self.installed.unlink()
        self.assertTrue(self.refresh()[0])
        self.assertFalse(self.installed.exists())

    def test_a_broken_download_changes_nothing(self):
        changed, _ = self.refresh(served=b"tampered\n")
        self.assertFalse(changed)
        self.assertEqual(self.installed.read_bytes(), self.OLD)

    def test_off_without_autoupdate_and_in_a_git_checkout(self):
        self.assertEqual(self.refresh(cfg={"autoUpdate": False}), (False, []))
        Path(self.tmp.name, "repo", ".git").mkdir()
        self.assertEqual(self.refresh(), (False, []))
        self.assertEqual(self.installed.read_bytes(), self.OLD)

    def test_a_refused_request_changes_nothing(self):
        def refuse(_self, url, data=None, raw=False):
            raise RuntimeError("403")
        with mock.patch.object(r.GitHub, "_request", refuse), mock.patch.object(r, "get_token", return_value=""):
            self.assertFalse(r.refresh_skill({}, self.folder, self.installed))
        self.assertEqual(self.installed.read_bytes(), self.OLD)



if __name__ == "__main__":
    unittest.main()
