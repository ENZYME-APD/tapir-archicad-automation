"""Main's test shared by several Archicads (runner_parallel.MainInParts): every check runs exactly once, whatever fails
is run again in a fresh Archicad and that result counts, and one result comes out of it, or none at all."""
from __future__ import annotations

import json
import sys
import tempfile
import threading
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import runner_parallel as rp  # noqa: E402
import tapir_test_runner as r  # noqa: E402

AC30 = {"version": "30", "archicadExe": "Archicad.exe"}
NAMES = [f"c{i:02d}.json" for i in range(10)]


def row(name: str, ok=True, what: str = "x") -> dict:
    return {"check": name, "step": "1", "what": what, "ok": ok, "detail": "", "file": name}


class ShareTest(unittest.TestCase):
    def test_every_check_is_in_one_share_and_the_shares_take_as_long(self):
        checks = [Path(n) for n in NAMES]
        seconds = {n: 1.0 for n in NAMES} | {"c00.json": 9.0}
        shares = rp.share_out(checks, 4, seconds)
        self.assertEqual(sorted(p.name for s in shares for p in s), NAMES)
        self.assertIn(["c00.json"], [[p.name for p in s] for s in shares], "the long one alone")
        self.assertEqual(sorted(len(s) for s in shares), [1, 3, 3, 3])

    def test_untimed_checks_go_by_their_steps_and_few_checks_make_fewer_shares(self):
        with tempfile.TemporaryDirectory() as tmp:
            for name, steps in (("a.json", 30), ("b.json", 1), ("c.json", 1)):
                (Path(tmp) / name).write_text(json.dumps({"steps": [{}] * steps}))
            shares = rp.share_out(sorted(Path(tmp).iterdir()), 2, {})
            self.assertEqual([[p.name for p in s] for s in shares], [["a.json"], ["b.json", "c.json"]])
        self.assertEqual(len(rp.share_out([Path("a.json"), Path("b.json")], 4, {})), 2)


class PartsTest(unittest.TestCase):
    def go(self, session, names=NAMES, parts=4, stop=lambda: False, control=None):
        """All parts through the real run_jobs; session(names, fresh look?) gives the rows of one Archicad."""
        done, finished, sessions, lock = [], [], [], threading.Lock()

        def run_installed(ac, build, checks, control=r.NO_CONTROL, done=None):
            with control.testing():
                with lock:
                    sessions.append([p.name for p in checks])
                    count = len(sessions)
                control.check()
                return session([p.name for p in checks], count), "3.1.1", "30 INT"

        def prepare(work, own):
            return None, {"target": {"number": 50, "head": {"sha": "f" * 40}}, "sha": "f" * 40, "build": "b",
                          "checks": [Path(n) for n in names]}

        def finish(job, rows, version, label, note):
            finished.append((rows, label, note))
            return {"state": "tested"}
        group = rp.Group(parts)
        with mock.patch.object(r, "run_installed", side_effect=run_installed), \
                mock.patch.object(r, "known_seconds", return_value={n: 1.0 for n in names}):
            main = rp.MainInParts(group.at_once, AC30, prepare, finish, done.append)
            rp.run_jobs([main.part] * group.at_once, group, control or r.Control(), stop)
            main.close()
        return done, finished, sessions

    def test_each_check_once_and_one_result_in_the_usual_order(self):
        done, finished, sessions = self.go(lambda names, _: [row(n) for n in names])
        self.assertEqual(sorted(n for s in sessions for n in s), NAMES)
        self.assertEqual((len(sessions), len(finished), done), (4, 1, [{"state": "tested"}]))
        rows, label, note = finished[0]
        self.assertEqual(([x["file"] for x in rows], label), (NAMES, "30 INT"))
        self.assertIn("4 Archicads side by side", note)

    def test_what_failed_is_run_again_alone_and_that_result_counts(self):
        def session(names, count):
            again = names == ["c02.json", "c07.json"]
            return [row(n, ok=not (n == "c07.json" or (n == "c02.json" and not again))) for n in names]
        _, finished, sessions = self.go(session)
        self.assertEqual(sessions[4:], [["c02.json", "c07.json"]])
        rows, _, note = finished[0]
        self.assertEqual([x["file"] for x in rows], NAMES)
        self.assertEqual([x["file"] for x in rows if x["ok"] is False], ["c07.json"])
        self.assertIn("Failed at first and passed then: c02.json.", note)

    def test_checks_that_did_not_run_are_run_and_a_failure_of_no_check_stays(self):
        def session(names, count):
            rows = [row(n, None, r.NOT_RUN) if n == "c03.json" and len(names) > 1 else row(n) for n in names]
            return rows + ([dict(row("Archicad", False, "quit"), file=None)] if "c03.json" in names and len(names) > 1 else [])
        _, finished, sessions = self.go(session)
        rows = finished[0][0]
        self.assertEqual(sessions[4:], [["c03.json"]])
        self.assertEqual([x["ok"] for x in rows if x["file"] == "c03.json"], [True])
        self.assertEqual([x["what"] for x in rows if x["ok"] is False], ["quit"])

    def test_the_share_of_an_archicad_that_did_not_start_is_tested_all_the_same(self):
        def session(names, count):
            if "c00.json" in names and count <= 4:
                raise RuntimeError("Archicad shows a dialog")
            return [row(n) for n in names]
        done, finished, _ = self.go(session)
        self.assertEqual([x["file"] for x in finished[0][0]], NAMES)
        self.assertEqual(done, [{"state": "tested"}])

    def test_no_result_when_it_does_not_start_the_second_time_either(self):
        def session(names, count):
            if "c00.json" in names:
                raise RuntimeError("Archicad shows a dialog")
            return [row(n) for n in names]
        done, finished, _ = self.go(session)
        self.assertEqual((finished, [x["state"] for x in done]), ([], ["error"]))

    def test_stop_now_posts_nothing_and_says_so_once(self):
        control = r.Control()

        def session(names, count):
            control.stop_now()
            return [row(n) for n in names]
        done, finished, _ = self.go(session, control=control)
        self.assertEqual((finished, [x["state"] for x in done]), ([], ["stopped"]))

    def test_nothing_to_test_is_said_once_and_starts_no_archicad(self):
        done = []
        skipped = {"state": "skipped"}
        main = rp.MainInParts(4, AC30, lambda work, own: (skipped, None), mock.Mock(), done.append)
        with mock.patch.object(r, "run_installed", side_effect=AssertionError("no test")):
            rp.run_jobs([main.part] * 4, rp.Group(4), r.Control(), lambda: False)
        main.close()
        self.assertEqual(done, [skipped])


class CommentTest(unittest.TestCase):
    def test_the_posted_result_says_how_it_was_tested(self):
        body = r.comment_body([row("a.json")], "30 INT", "3.1.1", "f" * 40, note="<sub>Tested in 4 Archicads.</sub>\n")
        self.assertTrue(body.startswith("tapir-test: AC30 INT PASS 1/1 build fffffff"))
        self.assertIn("Tested in 4 Archicads.", body)


if __name__ == "__main__":
    unittest.main()
