"""runner_trace: the log file, and the threads' stacks when the window or a test stands still."""
from __future__ import annotations

import sys
import tempfile
import threading
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import runner_trace as t  # noqa: E402


class Clock:
    def __init__(self):
        self.now = 1000.0

    def __call__(self):
        return self.now


class TraceTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.folder = Path(self.tmp.name)
        self.clock = Clock()
        self.dumps = []
        self.dog = t.Watchdog(self.folder, on_dump=lambda path, why: self.dumps.append((path, why)),
                              window_limit=60, work_limit=1200, clock=self.clock, wall=lambda: 1_764_000_000.0)

    def tearDown(self):
        self.tmp.cleanup()

    def log(self) -> str:
        return (self.folder / t.LOG_NAME).read_text(encoding="utf-8")

    def test_every_line_goes_to_the_log_with_the_date(self):
        t.append_log(self.folder, "#2550 AC26 skipped", wall=lambda: 1_764_000_000.0)
        self.assertRegex(self.log(), r"^\d{4}-\d\d-\d\d \d\d:\d\d:\d\d #2550 AC26 skipped\n$")

    def test_a_long_log_starts_again_and_keeps_the_old_one(self):
        (self.folder / t.LOG_NAME).write_text("x" * (t.LOG_LIMIT + 1), encoding="utf-8")
        t.append_log(self.folder, "new")
        self.assertTrue(self.log().endswith(" new\n"))
        self.assertEqual(len((self.folder / t.OLD_LOG_NAME).read_text(encoding="utf-8")), t.LOG_LIMIT + 1)

    def test_a_window_that_stops_redrawing_leaves_every_threads_stack_once(self):
        self.clock.now += 59
        self.assertIsNone(self.dog.check())
        self.clock.now += 2
        path = self.dog.check()
        text = path.read_text(encoding="utf-8")
        self.assertIn("the window has not redrawn for 61 s", text)
        self.assertIn("--- thread MainThread", text)
        self.assertIn("test_a_window_that_stops_redrawing", text)  # this test's own frame is on the stack
        self.assertIn(str(path), self.log())
        self.assertEqual([why for _, why in self.dumps], ["the window has not redrawn for 61 s"])
        self.clock.now += 600
        self.assertIsNone(self.dog.check())  # once per stretch
        self.dog.window_beat()
        self.clock.now += 61
        self.assertIsNotNone(self.dog.check())  # a new stretch is written again

    def test_a_quiet_test_counts_only_while_one_runs(self):
        self.clock.now += 3600
        self.dog.window_beat()
        self.assertIsNone(self.dog.check())  # nothing runs: quiet is fine
        self.dog.busy(True)
        self.clock.now += 1199
        self.dog.window_beat()
        self.assertIsNone(self.dog.check())
        self.clock.now += 2
        self.dog.window_beat()
        self.assertIn("the test has reported nothing for 20 min", self.dog.check().read_text(encoding="utf-8"))
        self.dog.work_beat()
        self.dog.busy(False)
        self.clock.now += 5000
        self.dog.window_beat()
        self.assertIsNone(self.dog.check())

    def test_a_question_on_screen_is_no_hang(self):
        with self.dog.asking():
            self.clock.now += 600
            self.assertIsNone(self.dog.check())
        self.assertIsNone(self.dog.check())  # answering counts as the window moving again

    def test_the_stacks_name_the_other_threads(self):
        started, done = threading.Event(), threading.Event()

        def wait_here():
            started.set()
            done.wait(5)
        worker = threading.Thread(target=wait_here, name="tester-worker")
        worker.start()
        started.wait(5)
        try:
            stacks = t.thread_stacks()
        finally:
            done.set()
            worker.join()
        self.assertIn("--- thread tester-worker", stacks)
        self.assertIn("in wait_here", stacks)


if __name__ == "__main__":
    unittest.main()
