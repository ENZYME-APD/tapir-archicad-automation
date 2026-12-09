"""Archicad stops in a check (a crash, or no answer): that check gets the failed rows, and the checks after it
run in an Archicad started again (run_installed), at most RESTARTS times. Before, a check that crashed
Archicad (#3833) left every check after it untested, in a combined build every member's."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

AC = {"version": "30", "archicadExe": "Archicad.exe"}


class Session:
    """A fake Archicad: a check named crash* closes it, one named hang* stops it answering, one named close*
    closes its project, after which no new one opens."""

    def __init__(self, fail_start_after: int | None = None):
        self.running, self.starts, self.ran, self.closed = False, 0, [], 0
        self.fail_start_after = fail_start_after

    def run_checks(self, tapir, paths, control=r.NO_CONTROL, close_dialogs=False, done=None, runner_started=False):
        rows = []
        for path in paths:
            if path.stem.startswith("close"):
                self.ran.append(path.name)
                rows.append({"check": path.stem, "step": "-", "what": r.PROJECT_CLOSED, "ok": None, "file": path.name})
                if runner_started and path != paths[-1]:
                    exc = r.ProjectGone("no new project")
                    exc.rows, exc.version, exc.file = rows, "2.2.2", path.name
                    raise exc
                continue
            if path.stem.startswith(("crash", "hang")):
                if path.stem.startswith("crash"):
                    self.running = False
                exc = r.TapirError(f"no answer in {path.name}")
                exc.rows, exc.version, exc.file = rows + [{"check": path.stem, "step": "1", "what": "x", "ok": True,
                                                           "file": path.name}], "2.2.2", path.name
                raise exc
            self.ran.append(path.name)
            rows.append({"check": path.stem, "step": "1", "what": "x", "ok": True, "file": path.name})
            if done is not None:
                done(rows, "2.2.2")
        return rows, "2.2.2"

    def patches(self):
        session = self

        def start(install, control=r.NO_CONTROL, close_dialogs=False):
            if session.fail_start_after is not None and session.starts >= session.fail_start_after:
                raise RuntimeError("Archicad showed a dialog at start")
            session.starts += 1
            session.running = True
            return mock.Mock(return_value={})

        def close_now(install, tapir):
            session.running, session.closed = False, session.closed + 1
            return "Archicad was closed by force"

        def quit_(install, tapir, control=r.NO_CONTROL):
            session.running = False

        return [mock.patch.object(r, "crash_reporters", return_value=set()),
                mock.patch.object(r, "crash_reporter_running", return_value=False),
                mock.patch.object(r, "archicad_running", side_effect=lambda exe: session.running),
                mock.patch.object(r, "autosave_folders", return_value=[]),
                mock.patch.object(r, "archicad_label", return_value="30 GER"),
                mock.patch.object(r, "remember_language"),
                mock.patch.object(r, "run_checks", side_effect=self.run_checks),
                mock.patch.object(r.Installation, "__init__", lambda install, ac, addon_list=None: setattr(install, "ac", ac)),
                mock.patch.object(r.Installation, "install"),
                mock.patch.object(r.Installation, "own_version", return_value="2.0.0"),
                mock.patch.object(r.Installation, "start", start),
                mock.patch.object(r.Installation, "started", lambda install: {1} if session.running else set()),
                mock.patch.object(r.Installation, "shown", return_value=""),
                mock.patch.object(r.Installation, "close_now", close_now),
                mock.patch.object(r.Installation, "quit", quit_),
                mock.patch.object(r.Installation, "put_away_autosave", return_value=[]),
                mock.patch.object(r.Installation, "restore")]

    def run(self, names, done=None):
        patches = self.patches()
        for p in patches:
            p.start()
        try:
            return r.run_installed(AC, Path("b.apx"), [Path(n) for n in names], r.NO_CONTROL, done)
        finally:
            for p in reversed(patches):
                p.stop()


class RestartTest(unittest.TestCase):
    def test_the_checks_after_a_crash_run_in_an_archicad_started_again(self):
        session = Session()
        rows, version, label = session.run(["a.json", "crash.json", "b.json", "c.json"])
        self.assertEqual(session.starts, 2)
        self.assertEqual(session.ran, ["a.json", "b.json", "c.json"])
        failed = [(x["what"], x["file"]) for x in rows if x["ok"] is False]
        self.assertEqual(failed, [("connection", "crash.json"), ("crash", "crash.json")])
        self.assertEqual((version, label), ("2.2.2", "30 GER"))

    def test_an_archicad_that_stops_answering_is_closed_and_started_again(self):
        session = Session()
        rows, _, _ = session.run(["hang.json", "b.json"])
        self.assertEqual((session.starts, session.closed), (2, 1))
        self.assertEqual(session.ran, ["b.json"])
        self.assertEqual([(x["what"], x["file"]) for x in rows if x["ok"] is False], [("connection", "hang.json")])

    def test_after_restarts_the_rest_is_not_run(self):
        names = [f"crash{i}.json" for i in range(r.RESTARTS + 1)] + ["b.json"]
        session = Session()
        rows, _, _ = session.run(names)
        self.assertEqual(session.starts, r.RESTARTS + 1)
        self.assertEqual(session.ran, [])
        self.assertEqual([(x["what"], x["ok"]) for x in rows if x["file"] == "b.json"], [(r.NOT_RUN, None)])

    def test_an_archicad_that_does_not_start_again_leaves_the_rest_not_run(self):
        session = Session(fail_start_after=1)
        rows, _, _ = session.run(["crash.json", "b.json", "c.json"])
        not_run = [x for x in rows if x["what"] == r.NOT_RUN]
        self.assertEqual([x["file"] for x in not_run], ["b.json", "c.json"])
        self.assertIn("did not start again", not_run[0]["detail"])

    def test_a_crash_in_the_last_check_starts_nothing(self):
        session = Session()
        rows, _, _ = session.run(["a.json", "crash.json"])
        self.assertEqual(session.starts, 1)
        self.assertEqual(rows[-1]["what"], "crash")

    def test_a_closed_project_starts_archicad_again_without_a_failure(self):
        # close_project.json closed Archicad's only project in Archicad 28 and 30 GER, NewProject cannot open one
        # then (Archicad refuses every command with 4001), and every check after it stopped at 'scratch project'.
        session = Session()
        rows, _, _ = session.run(["a.json", "close.json", "b.json", "c.json"])
        self.assertEqual((session.starts, session.closed), (2, 1))
        self.assertEqual(session.ran, ["a.json", "close.json", "b.json", "c.json"])
        self.assertEqual([x for x in rows if x["ok"] is False], [])
        self.assertEqual([x["what"] for x in rows if x["file"] == "close.json"], [r.PROJECT_CLOSED])

    def test_a_closed_project_in_the_last_check_starts_nothing(self):
        session = Session()
        session.run(["a.json", "close.json"])
        self.assertEqual(session.starts, 1)

    def test_done_gets_the_rows_of_the_whole_test_so_far(self):
        seen = []
        Session().run(["a.json", "crash.json", "b.json"], lambda rows, version, label: seen.append(
            ([x["file"] for x in rows], version, label)))
        self.assertEqual(seen[0], (["a.json"], "2.2.2", "30 GER"))
        # after the restart: the first Archicad's rows, the crash, and the new one's
        self.assertEqual(seen[-1][0], ["a.json", "crash.json", "crash.json", "crash.json", "b.json"])


if __name__ == "__main__":
    unittest.main()
