"""Tests for the filters above the window's list (runner_filter): what they show, which need no window; and that
the window's list keeps its selection, and never offers a hidden row to a test, which do."""
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import runner_filter as f  # noqa: E402
import tapir_test_runner as r  # noqa: E402


def row(number=1, title="A change", labels="needs-test", results=(), **more) -> dict:
    return {"number": number, "title": title, "branch": "own", "labels": labels, "testable": True,
            "try": "needs-try" in labels, "every": False, "related": 0, "checks": 1, "builds": ["30"],
            "build": "done", "last": list(results)[-2:], "results": list(results), "again": ""} | more


def unread(number=1, **more) -> dict:
    return row(number, **more) | {"checks": None, "builds": None, "build": None, "last": None, "results": None}


def chosen(rows, **filters) -> list[int]:
    return [p["number"] for p in rows if f.matches(p, {**f.NO_FILTER, **filters})]


class LabelTest(unittest.TestCase):
    def test_what_decides_about_a_merge_comes_first(self):
        self.assertEqual(f.labels_text(row(labels="refactor,needs-test,bug,needs-maintainer")),
                         "needs-maintainer, needs-test, bug, refactor")

    def test_no_labels(self):
        self.assertEqual(f.labels_of(row(labels="-")), [])
        self.assertEqual(f.labels_text(row(labels="-")), "-")

    def test_the_choices_are_the_labels_in_the_list(self):
        rows = [row(labels="needs-test,refactor"), row(labels="-"), row(labels="needs-test")]
        self.assertEqual(f.label_choices(rows), ["needs-test", "refactor"])

    def test_a_chosen_label_stays_a_choice_when_no_row_has_it_any_more(self):
        self.assertEqual(f.label_choices([row(labels="refactor")], "needs-try"), ["needs-try", "refactor"])


class StateTest(unittest.TestCase):
    def states(self, **more) -> set[str]:
        return f.states_of(row(**more))

    def test_ready_to_test(self):
        self.assertEqual(self.states(), {"ready"})
        self.assertEqual(self.states(labels="-"), set())  # nobody asked for a test
        self.assertEqual(self.states(testable=False), set())  # in a fork that is not trusted
        self.assertEqual(f.states_of(row(labels="test-me"), "test-me"), {"ready"})  # "label" in the configuration

    def test_a_result_for_the_newest_commit_counts(self):
        self.assertEqual(self.states(results=["AC30 INT PASS 5/5 build 1a2b3c4"]), {"passed"})
        self.assertEqual(self.states(results=["AC30 PASS 5/5 build 1a2b3c4"]), {"passed"})  # no language named
        self.assertEqual(self.states(results=["AC30 INT FAIL 3/5 build 1a2b3c4"]), {"failed"})

    def test_a_result_for_an_older_commit_does_not(self):
        for old in ("AC30 INT PASS 5/5 build 1a2b3c4 (older commit)", "AC30 INT FAIL 3/5 build 1a2b3c4 (older commit)"):
            self.assertEqual(self.states(results=[old]), {"ready"})

    def test_one_failed_version_is_failed_also_behind_the_two_the_last_column_shows(self):
        results = ["AC28 INT FAIL 3/5", "AC29 INT PASS 5/5", "AC30 INT PASS 5/5"]
        self.assertEqual(self.states(results=results), {"failed"})

    def test_a_later_result_of_the_same_archicad_replaces_the_one_before(self):
        self.assertEqual(self.states(results=["AC30 INT FAIL 3/5", "AC30 INT PASS 5/5"]), {"passed"})
        self.assertEqual(self.states(results=["AC30 GER FAIL 3/5", "AC30 INT PASS 5/5"]), {"failed"})

    def test_to_try_by_hand(self):
        self.assertEqual(self.states(labels="needs-try"), {"try"})
        self.assertEqual(self.states(labels="needs-try", results=["tried AC30 INT WORKS build 1a2b3c4"]), {"passed"})
        self.assertEqual(self.states(labels="needs-try", results=["tried AC30 INT PROBLEM build 1a2b3c4"]), {"failed"})

    def test_a_passed_test_leaves_the_try_to_do(self):
        both = "needs-test,needs-try"
        self.assertEqual(self.states(labels=both), {"ready", "try"})
        self.assertEqual(self.states(labels=both, results=["AC30 INT PASS 5/5"]), {"passed", "try"})

    def test_without_a_build_there_is_nothing_to_test_yet(self):
        self.assertEqual(self.states(builds=[], build="building"), {"nobuild"})
        self.assertEqual(self.states(builds=[], labels="needs-try"), {"nobuild"})

    def test_held_is_not_in_the_work_to_do_but_keeps_its_result(self):
        for label in ("needs-maintainer", "do-not-merge"):
            self.assertEqual(self.states(labels=f"needs-test,needs-try,{label}"), {"held"})
            self.assertEqual(self.states(labels=label, results=["AC30 INT PASS 5/5"]), {"held", "passed"})

    def test_while_its_details_are_read_only_the_labels_are_known(self):
        self.assertEqual(f.states_of(unread()), set())
        self.assertEqual(f.states_of(unread(labels="do-not-merge")), {"held"})

    def test_reads_results_as_the_runner_writes_them(self):
        head = "1a2b3c4d5e"
        for body, state in ((f"{r.RESULT_MARKER} AC30 INT PASS 5/5 build 1a2b3c4 tapir 2.2.1", "passed"),
                            (f"{r.RESULT_MARKER} AC30 INT FAIL 3/5 build 1a2b3c4 tapir 2.2.1 new 2", "failed"),
                            (f"{r.RESULT_MARKER} AC30 INT FAIL 3/5 build 9999999 tapir 2.2.1", "ready"),
                            (r.try_comment(False, "30 INT", "2.2.1", head, "", "tester"), "failed")):
            self.assertIn(state, self.states(results=[r.last_result(body, head)]), body)


class FilterTest(unittest.TestCase):
    ROWS = [row(4123, "ModifyStairs keeps the direction", "needs-test"),
            row(4212, "Zone stamps in CreateZones", "needs-test,refactor"),
            row(12, "Stairs in the palette", "needs-try"),
            row(4300, "Split 4123 into parts", "refactor,do-not-merge")]

    def test_no_filter_shows_everything(self):
        self.assertEqual(chosen(self.ROWS), [4123, 4212, 12, 4300])
        self.assertEqual(chosen(self.ROWS, text="  "), [4123, 4212, 12, 4300])

    def test_search_in_number_and_title(self):
        self.assertEqual(chosen(self.ROWS, text="STAIRS"), [4123, 12])
        self.assertEqual(chosen(self.ROWS, text="stairs direction"), [4123])
        self.assertEqual(chosen(self.ROWS, text="4123"), [4123, 4300])
        self.assertEqual(chosen(self.ROWS, text="#4123"), [4123])
        self.assertEqual(chosen(self.ROWS, text="#12"), [12])
        self.assertEqual(chosen(self.ROWS, text="nothing like it"), [])

    def test_a_label_is_matched_whole(self):
        self.assertEqual(chosen(self.ROWS, label="refactor"), [4212, 4300])
        self.assertEqual(chosen(self.ROWS, label="needs"), [])

    def test_the_filters_combine(self):
        self.assertEqual(chosen(self.ROWS, label="refactor", state="ready"), [4212])
        self.assertEqual(chosen(self.ROWS, text="stairs", state="ready"), [4123])
        self.assertEqual(chosen(self.ROWS, text="stairs", label="refactor"), [])

    def test_the_count(self):
        self.assertEqual(f.count_text(12, 72, True), "12 of 72 shown")
        self.assertEqual(f.count_text(72, 72, False), "All 72 shown")
        self.assertEqual(f.count_text(0, 0, True), "")  # nothing read yet

    def test_a_configuration_that_cannot_be_read_filters_nothing(self):
        for saved in (None, "ready", [], {"state": "gone", "label": 3, "text": None}):
            self.assertEqual(f.clean(saved), f.NO_FILTER)
            self.assertFalse(f.active(f.clean(saved)))
        self.assertEqual(f.clean({"state": "ready", "more": 1}), {"text": "", "label": "", "state": "ready"})

    def test_a_row_read_again_keeps_its_details_until_the_new_ones_arrive(self):
        old = row(1, results=["AC30 INT PASS 5/5"])
        kept = f.keep_details(old, unread(1, title="New title", labels="do-not-merge"))
        self.assertEqual((kept["title"], kept["labels"], kept["builds"]), ("New title", "do-not-merge", ["30"]))
        self.assertEqual(f.states_of(kept), {"held", "passed"})
        new = row(1, builds=[])
        self.assertIs(f.keep_details(old, new), new)
        self.assertEqual(f.keep_details(None, unread(1)), unread(1))


class WindowTest(unittest.TestCase):
    """The real window, never shown (withdrawn), with nothing read from GitHub."""

    def setUp(self):
        try:
            import tkinter
            import runner_gui
        except ImportError:  # no tkinter here
            self.skipTest("tkinter is not installed")
        self.gui = runner_gui
        try:
            self.root = tkinter.Tk()
        except tkinter.TclError:
            self.skipTest("no screen here")
        self.root.withdraw()
        self.addCleanup(self.root.destroy)
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.config = Path(tmp.name) / "runner.json"
        self.config.write_text('{"archicads": [], "pollMinutes": 15}', encoding="utf-8")
        for target, name, value in ((r.host, "state_dir", lambda: Path(tmp.name)),
                                    (runner_gui.runner_trace, "Watchdog", mock.Mock()),
                                    (runner_gui.RunnerWindow, "refresh", mock.Mock()),
                                    (runner_gui.RunnerWindow, "check_runner_version", mock.Mock()),
                                    (runner_gui.RunnerWindow, "pump", mock.Mock())):
            patch = mock.patch.object(target, name, value)
            patch.start()
            self.addCleanup(patch.stop)
        self.window = self.open()

    def open(self):
        return self.gui.RunnerWindow(self.root, r.load_config(self.config))

    def listed(self) -> list[int]:
        return [int(i) for i in self.window.table.get_children()]

    ROWS = [row(4, "Walls"), row(3, "Zones", "needs-try"), row(2, "Doors", "needs-test,do-not-merge"), row(1, "Slabs")]

    def test_test_selected_takes_only_rows_that_are_seen(self):
        self.window.fill(self.ROWS)
        self.window.table.selection_set("4", "2")
        self.window.find.set("walls")
        self.window.run = mock.Mock()
        self.window.test_selected()
        self.window.run.assert_called_once_with([4])
        self.window.reset_filters()
        self.assertEqual(self.listed(), [4, 3, 2, 1])  # back in their places
        self.window.run.reset_mock()
        self.window.test_selected()
        self.window.run.assert_called_once_with([4])  # a row that comes back is not selected by itself

    def test_everything_due_takes_no_notice_of_the_filters(self):
        self.window.fill(self.ROWS)
        self.window.find.set("walls")
        self.window.run = mock.Mock()
        self.window.test_due(automatic=True)
        self.window.run.assert_called_once_with(None)

    def test_a_refresh_keeps_the_selection_and_the_filters(self):
        self.window.fill(self.ROWS)
        self.window.state_box.current(1)
        self.window.filter_changed()
        self.assertEqual(self.listed(), [4, 1])
        self.window.table.selection_set("1")
        for number in (5, 4, 3, 1):  # 5 is new, 2 was merged
            self.window.handle("row", unread(number, labels="needs-try" if number == 3 else "needs-test"))
        self.assertEqual(self.listed(), [4, 1])  # not away while its details are read
        self.window.handle("rows", [row(5), *self.ROWS[:2], self.ROWS[3]])
        self.assertEqual(self.listed(), [5, 4, 1])
        self.assertEqual(self.window.table.selection(), ("1",))
        self.assertEqual(self.window.count_text.cget("text"), "3 of 4 shown")

    def test_the_columns_fit_the_smallest_window(self):
        for total in (660, 700, 1040, 1600):
            widths = self.gui.column_widths(total)
            self.assertLessEqual(sum(widths.values()), total)
            self.assertGreater(sum(widths.values()), total - 10)
            self.assertGreaterEqual(widths["labels"], 120)  # "needs-maintainer" can be read

    def test_the_next_start_has_the_same_filters(self):
        self.window.fill(self.ROWS)
        self.window.find.set("o")
        self.window.label_box.set("needs-try")
        self.window.state_box.current(2)
        self.window.filter_changed()
        self.window.save_filters()
        saved = json.loads(self.config.read_text(encoding="utf-8"))
        self.assertEqual(saved, {"archicads": [], "pollMinutes": 15,
                                 "listFilter": {"text": "o", "label": "needs-try", "state": "try"}})
        self.window = self.open()
        self.assertEqual((self.window.find.get(), self.window.label_box.get(), self.window.state_box.get()),
                         ("o", "needs-try", "To try by hand"))
        self.window.fill(self.ROWS)
        self.assertEqual(self.listed(), [3])


if __name__ == "__main__":
    unittest.main()
