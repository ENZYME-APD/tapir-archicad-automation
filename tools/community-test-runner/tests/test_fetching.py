"""What a test needs from GitHub, in few requests: the check files by git's ids, kept on this computer
(GitHub.check_contents), and the next builds while the tests before them run (runner_ahead)."""
from __future__ import annotations

import base64
import io
import sys
import tempfile
import threading
import time
import unittest
import urllib.error
import zipfile
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import runner_ahead  # noqa: E402
import tapir_test_runner as r  # noqa: E402

FOLDER = "archicad-addon/Test/checks/"


class Repository:
    """GitHub's answers about one commit's check files; asked: the requests it got."""

    def __init__(self, count: int):
        self.files = {f"c{i:03d}.json": b'{"title": "%d"}\n' % i for i in range(count)}
        self.asked: list[str] = []
        self.in_archive = dict(self.files)
        self.trees = True

    def __call__(self, url, data=None, raw=False):
        self.asked.append(url)
        if url.startswith("git/trees/"):
            if not self.trees:
                raise urllib.error.HTTPError(url, 502, "Bad Gateway", {}, None)
            return {"truncated": False, "tree": [{"path": n, "type": "blob", "sha": r.git_blob_sha(d)}
                                                 for n, d in self.files.items()]}
        if url.startswith("zipball/"):
            out = io.BytesIO()
            with zipfile.ZipFile(out, "w") as zf:
                for name, data in self.in_archive.items():
                    zf.writestr(f"repo-abc/{FOLDER}{name}", data)
            return out.getvalue()
        name = url.partition("?")[0].rpartition("/")[2]
        if name not in self.files:
            raise urllib.error.HTTPError(url, 404, "Not Found", {}, None)
        return {"content": base64.b64encode(self.files[name]).decode()}

    def count(self, start: str) -> int:
        return sum(1 for url in self.asked if url.startswith(start))


class CheckFilesTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name)
        patch = mock.patch.object(r.host, "state_dir", return_value=self.folder / "state")
        patch.start()
        self.addCleanup(patch.stop)

    def fetch(self, repository, names, own=()):
        gh = r.GitHub("o/r", "t")
        repository.asked.clear()
        dest = Path(tempfile.mkdtemp(dir=self.folder))
        with mock.patch.object(gh, "check_paths", return_value=[FOLDER + n for n in own]), \
                mock.patch.object(gh, "_request", side_effect=repository):
            return {p.name: p.read_bytes() for p in gh.check_files(1, "abc", FOLDER, dest, False, list(names))}

    def test_every_check_in_one_download_and_none_the_next_time(self):
        repository = Repository(200)
        self.assertEqual(self.fetch(repository, repository.files), repository.files)
        self.assertEqual((len(repository.asked), repository.count("zipball/")), (2, 1))
        repository.files["c007.json"] = b"changed"
        self.assertEqual(self.fetch(repository, repository.files), repository.files)
        self.assertEqual((len(repository.asked), repository.count("contents/")), (2, 1), "only the one that changed")

    def test_a_file_the_archive_has_with_other_content_is_fetched_itself(self):
        repository = Repository(100)
        repository.in_archive["c001.json"] = b"not what git has"
        del repository.in_archive["c002.json"]
        self.assertEqual(self.fetch(repository, repository.files), repository.files)
        self.assertEqual(repository.count("contents/"), 2)

    def test_a_kept_file_that_was_changed_on_disk_is_not_used(self):
        repository = Repository(3)
        self.fetch(repository, repository.files)
        for path in (self.folder / "state" / "check-files").iterdir():
            path.write_bytes(b"damaged")
        self.assertEqual(self.fetch(repository, repository.files), repository.files)

    def test_a_related_check_that_is_gone_is_left_out_and_an_own_one_is_an_error(self):
        repository = Repository(3)
        self.assertEqual(sorted(self.fetch(repository, ["c000.json", "gone.json"])), ["c000.json"])
        with self.assertRaises(urllib.error.HTTPError):
            self.fetch(repository, [], own=["gone.json"])

    def test_without_gits_ids_each_file_is_fetched_as_before(self):
        repository = Repository(5)
        repository.trees = False
        self.assertEqual(self.fetch(repository, repository.files), repository.files)
        self.assertEqual(repository.count("contents/"), 5)


class FakeGitHub:
    def __init__(self):
        self.ahead, self.fetched = {}, []

    def build_run(self, sha):
        return {"id": int(sha)}

    def addon_artifact(self, run, version):
        return {"id": run * 100 + int(version), "archive_download_url": f"{run}/{version}"}

    def _request(self, url, raw=False):
        self.fetched.append(url)
        if url.startswith("3/"):
            raise OSError("no answer")
        return url.encode()


def wait(condition) -> bool:
    end = time.monotonic() + 5
    while not condition() and time.monotonic() < end:
        time.sleep(0.01)
    return condition()


class AheadTest(unittest.TestCase):
    PULLS = [{"number": n, "head": {"sha": str(n)}} for n in range(1, 7)]

    def test_the_next_builds_wait_and_no_more_than_there_is_room_for(self):
        gh = FakeGitHub()
        with runner_ahead.Ahead(gh, self.PULLS, [{"version": "30"}], lambda pull, ac: pull["number"] != 2, 2) as ahead:
            self.assertTrue(wait(lambda: gh.fetched == ["1/30", "3/30"]))
            time.sleep(0.05)
            self.assertEqual(gh.fetched, ["1/30", "3/30"], "2 is not tested in this pass, and there is no room for 4")
            with ahead.test_of(1):
                self.assertEqual(gh.ahead[130].result(1), b"1/30")
                self.assertTrue(wait(lambda: "4/30" in gh.fetched))
            self.assertNotIn(130, gh.ahead, "a build its test did not use is not kept")
        self.assertEqual(gh.ahead, {})

    def test_a_test_takes_its_build_from_there_and_fetches_it_itself_when_that_failed(self):
        gh = r.GitHub("o/r", "t")
        artifact = {"id": 9, "name": f"Tapir Add-On AC30 {r.host.PLATFORM}", "expired": False, "archive_download_url": "zip"}
        out = io.BytesIO()
        zipfile.ZipFile(out, "w").close()

        def answer(url, data=None, raw=False):
            asked.append(url)
            return out.getvalue() if raw else {"artifacts": [artifact]}
        for error, downloads in ((None, 0), (OSError("x"), 1)):
            asked: list[str] = []
            build = gh.ahead[9] = r.Future()
            threading.Timer(0.05, (lambda: build.set_result(out.getvalue())) if error is None
                            else (lambda: build.set_exception(error))).start()
            with mock.patch.object(gh, "_request", side_effect=answer), \
                    mock.patch.object(r.host, "unpack_build", return_value=Path("b.apx")):
                self.assertEqual(gh.run_artifact(7, "30", Path(".")), Path("b.apx"))
            self.assertEqual((asked.count("zip"), gh.ahead), (downloads, {}))


if __name__ == "__main__":
    unittest.main()
