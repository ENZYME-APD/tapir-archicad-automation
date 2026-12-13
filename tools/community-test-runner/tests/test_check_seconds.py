"""How long each check file took: run_checks puts it on its rows, and a result names the slow ones, so
a test that takes hours shows which checks make it long."""

import itertools
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import tapir_test_runner as r  # noqa: E402
from test_runner import FakeArchicad  # noqa: E402


def rows(seconds: dict) -> list[dict]:
    return [{"check": f[:-5], "step": "1", "what": "ok", "ok": True, "detail": "", "file": f, "seconds": s}
            for f, s in seconds.items()]


class CheckSecondsTest(unittest.TestCase):
    def test_run_checks_times_each_check_file(self):
        folder = Path(tempfile.mkdtemp())
        specs = []
        for name in ("first", "second"):
            spec = folder / f"{name}.json"
            spec.write_text(json.dumps({"title": name, "steps": [
                {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
            specs.append(spec)
        clock = itertools.count(0, 7.0)  # every look at the clock is 7 s later
        with mock.patch.object(r.time, "monotonic", side_effect=lambda: next(clock)):
            result, _ = r.run_checks(FakeArchicad(), specs)
        self.assertEqual([(row["file"], row["seconds"]) for row in result], [("first.json", 7.0), ("second.json", 7.0)])

    def test_a_result_names_the_slow_checks_slowest_first(self):
        body = r.comment_body(rows({"fast.json": 2.0, "slow.json": 75.0, "slower.json": 600.0}), "30", "2.2.1", "abcdef123")
        self.assertIn("The checks took 11.3 min; the slowest: `slower.json` 10.0 min, `slow.json` 75 s.", body)
        self.assertIn("- `slower.json`: 1 of 1 rows passed, 10.0 min", body)
        self.assertIn("- `fast.json`: 1 of 1 rows passed\n", body)

    def test_no_line_when_every_check_is_quick(self):
        body = r.comment_body(rows({"a.json": 3.0, "b.json": 12.0}), "30", "2.2.1", "abcdef123")
        self.assertNotIn("slowest", body)
        self.assertIn("- `b.json`: 1 of 1 rows passed, 12 s", body)

    def test_at_most_five_are_named(self):
        line = r.slowest_checks(rows({f"c{n}.json": 60.0 + n for n in range(8)}))[1]
        self.assertTrue(line.endswith("`c3.json` 63 s and 3 more."), line)


if __name__ == "__main__":
    unittest.main()
