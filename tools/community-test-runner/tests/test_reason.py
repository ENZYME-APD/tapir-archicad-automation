"""A failing row says why the command failed, so the report is enough to fix it (#3759)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

import tapir_test_runner as r  # noqa: E402


def refused(message):
    return {"success": False, "error": {"code": -1, "message": message}}


def rows_of(answer, **step):
    spec = {"steps": [dict({"id": "s", "command": "ModifyRoofs", "creates": False}, **step)]}
    return r.CheckRun(lambda *_: answer, spec, "c").run()


class ReasonTest(unittest.TestCase):
    def test_a_failed_success_row_has_the_items_message(self):
        answer = {"executionResults": [refused("the first"), refused("Archicad did not apply edgeTrim.")]}
        row, = rows_of(answer, expect=[{"path": "executionResults[1].success", "eq": True}])
        self.assertFalse(row["ok"])
        self.assertIn("ModifyRoofs answered: Archicad did not apply edgeTrim.", row["detail"])
        self.assertNotIn("the first", row["detail"])

    def test_a_missing_value_has_the_message_of_the_answer(self):
        answer = {"error": {"code": -1, "message": "Archicad made it 962 x 720 pixels."}}
        rows = rows_of(answer, expect=[{"path": "width", "eq": 1600}, {"path": "height", "eq": 900}])
        self.assertIn("Archicad made it 962 x 720 pixels.", rows[0]["detail"])
        self.assertNotIn("962", rows[1]["detail"])  # once per step

    def test_a_save_that_fails_has_the_whole_message(self):
        message = "Archicad did not keep every setting: " + "x" * 300 + " END"
        row, = rows_of({"elements": [{"error": {"code": -1, "message": message}}]}, save={"s": "elements[0].elementId.guid"})
        self.assertIn("END", row["detail"])

    def test_the_message_of_another_item_is_not_this_ones_reason(self):
        answer = {"executionResults": [{"success": True}, refused("the second")]}
        row, = rows_of(answer, expect=[{"path": "executionResults[0].success", "eq": False}])
        self.assertNotIn("the second", row["detail"])

    def test_a_message_the_row_already_shows_is_not_said_twice(self):
        answer = {"executionResults": [refused("Archicad says no")]}
        row, = rows_of(answer, expect=[{"path": "executionResults[0].error.message", "contains": "yes"}])
        self.assertEqual(row["detail"].count("Archicad says no"), 1)

    def test_an_answer_without_an_error_is_as_before(self):
        row, = rows_of({"hSize": 641}, expect=[{"path": "hSize", "eq": 640}])
        self.assertEqual(row["detail"], "641 (want == 640)")

    def test_a_long_value_is_cut(self):
        row, = rows_of({"image": "A" * 5000}, expect=[{"path": "image", "ne": "A" * 5000}])
        self.assertLess(len(row["detail"]), 2 * r.REASON_LENGTH + 50)


if __name__ == "__main__":
    unittest.main()
