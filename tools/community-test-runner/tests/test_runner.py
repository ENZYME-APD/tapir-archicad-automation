"""Tests for the check engine, against a small in-memory Archicad.

FakeArchicad models what was measured live on AC26/AC28 in October 2026: `fixed=True` behaves like
the verified fix builds (#750-#753), `fixed=False` like release 1.7.0 for the two unmerged fixes
(a nonexistent guid counts as deleted and rolls back a real deletion listed before it; treadDepth
is ignored).
"""
from __future__ import annotations

import itertools
import json
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import tapir_test_runner as r  # noqa: E402

CHECKS = sorted((HERE.parent / "checks").glob("*.json"))
CHECK_DIR = HERE.parents[2] / "archicad-addon" / "Test" / "checks"


class FakeArchicad:
    def __init__(self, fixed=True, version="1.7.0", untitled=True, archicad=28):
        self.fixed, self.version, self.untitled, self.archicad = fixed, version, untitled, archicad
        self.ids = (f"G-{i:04d}" for i in itertools.count())
        self.elements: dict[str, dict] = {}
        self.stories = [{"index": 0, "name": "S0", "level": 0.0}]
        self.act = 0
        self.calls: list[str] = []
        self.progress: list[dict] = []  # what ShowScriptProgress was sent, in order
        self.stop_clicked = False       # the palette's Stop button was clicked: ShowScriptProgress answers it

    def _new(self, kind, **data):
        guid = next(self.ids)
        self.elements[guid] = dict(data, kind=kind)
        return {"elementId": {"guid": guid}}

    def __call__(self, command, params=None, timeout=None):
        p = params or {}
        self.calls.append(command)
        if command == "GetAddOnVersion":
            return {"version": self.version}
        if command == "API.GetProductInfo":
            return {"version": self.archicad, "buildNumber": 7006, "languageCode": "GER"}
        if command == "GetProjectInfo":
            return {"isUntitled": self.untitled}
        if command == "ShowScriptProgress":
            self.progress.append(dict(p))
            return {"shown": True, "stopRequested": self.stop_clicked and not p.get("end")}
        if command == "SetDialogAutoClose":
            self.auto_close = p["enabled"]
            return {"success": True}
        if command == "GetElementsByType":
            return {"elements": [{"elementId": {"guid": g}} for g, e in self.elements.items() if e["kind"] == p["elementType"]]}
        if command == "CreateWalls":
            return {"elements": [{"error": {"code": -2130313112, "message": "refused"}} if w.get("refuse") else self._new("Wall")
                                 for w in p["wallsData"]]}
        if command == "UnlockElements":
            for e in p["elements"]:
                self.elements.get(e["elementId"]["guid"], {}).pop("locked", None)
            return {"executionResults": [{"success": True} for _ in p["elements"]]}
        if command == "DeleteElements":
            guids = [e["elementId"]["guid"] for e in p["elements"]]
            if any(self.elements.get(g, {}).get("locked") for g in guids):
                return {"executionResults": [{"success": False, "error": {"code": -2130313113, "message": "locked"}}
                                             for _ in guids]}
            if self.fixed:
                results = []
                for g in guids:
                    if g in self.elements:
                        del self.elements[g]
                        results.append({"success": True})
                    else:
                        results.append({"success": False, "error": {"code": -2130313115}})
                return {"executionResults": results}
            # 1.7.0: a missing guid after a real one rolls the whole call back; missing guids count as gone
            first_missing = next((i for i, g in enumerate(guids) if g not in self.elements), None)
            rolled_back = first_missing is not None and first_missing > 0
            if not rolled_back:
                for g in guids:
                    self.elements.pop(g, None)
            return {"executionResults": [{"success": g not in self.elements} if not rolled_back or g not in self.elements
                                         else {"success": False, "error": {"code": -2130313115}} for g in guids]}
        if command == "SetStories":
            self.stories = [{"index": s.get("index", i), "name": s["name"], "level": s["level"]} for i, s in enumerate(p["stories"])]
            self.act = min(self.act, len(self.stories) - 1)
            return {"success": True}
        if command == "GetStories":
            return {"actStory": self.act, "stories": self.stories}
        if command == "ChangeWindow":
            i = p.get("storyIndex")
            if i is None or not any(s["index"] == i for s in self.stories):
                return {"success": False, "error": {"code": -2130313114}}
            self.act = i
            return {"success": True}
        if command == "CreateStairs":
            out = []
            for s in p["stairsData"]:
                going = s.get("treadDepth", 0.3) if self.fixed else 0.32
                run = (s.get("stepNum", 16) - 1) * going + 0.65
                b = s["baseLinePoints"][0]
                out.append(self._new("Stair", box={"xMin": b["x"], "xMax": b["x"] + run, "yMin": b["y"] - 1, "yMax": b["y"],
                                                   "zMin": 0, "zMax": s["totalHeight"]}))
            return {"elements": out}
        if command == "Get3DBoundingBoxes":
            return {"boundingBoxes3D": [{"boundingBox3D": self.elements[e["elementId"]["guid"]]["box"]} for e in p["elements"]]}
        if command == "CreateTexts":
            return {"elements": [self._new("Text", text=t["text"], height=t["height"]) for t in p["textsData"]]}
        if command == "CreateLabels":
            return {"elements": [self._new("Label", text=lb["text"], style={"height": 2.5}) for lb in p["labelsData"]]}
        if command == "ModifyLabels":
            for item in p["labelsWithDetails"]:
                element = self.elements[item["elementId"]["guid"]]
                element["text"] = item.get("text", element["text"])
                element["style"] = dict(element["style"], **item.get("style", {}))
            return {"executionResults": [{"success": True} for _ in p["labelsWithDetails"]]}
        if command == "CreateRoofs":
            return {"elements": [self._new("Roof", thickness=rf["thickness"] if rf.get("structureType") == "Basic" else 0.345)
                                 for rf in p["roofsData"]]}
        if command == "GetDetailsOfElements":
            return {"detailsOfElements": [{"details": {k: v for k, v in self.elements[e["elementId"]["guid"]].items() if k != "kind"}}
                                          for e in p["elements"]]}
        if command == "SetDetailsOfElements":
            for item in p["elementsWithDetails"]:
                self.elements[item["elementId"]["guid"]].update(item["details"].get("typeSpecificDetails", {}))
            return {"executionResults": [{"success": True} for _ in p["elementsWithDetails"]]}
        if command == "ModifyTexts":
            for item in p["textsWithDetails"]:
                self.elements[item["elementId"]["guid"]]["text"] = item["text"]
            return {"executionResults": [{"success": True} for _ in p["textsWithDetails"]]}
        raise AssertionError(f"FakeArchicad does not know {command}")


class EngineTest(unittest.TestCase):
    def test_resolve_paths_and_wildcards(self):
        data = {"elements": [{"elementId": {"guid": "a"}}, {"elementId": {"guid": "b"}}], "x": {"y": [0, 5]}}
        self.assertEqual(r.resolve(data, "x.y[1]"), 5)
        self.assertEqual(r.resolve(data, "elements[*].elementId.guid"), ["a", "b"])
        with self.assertRaises(KeyError):
            r.resolve(data, "x.z")

    def test_resolve_finds_a_key_with_dots(self):
        # GetElementFields returns every field under its whole path as one key.
        data = {"elementFields": [{"fields": {"defSegment.zOffset": 0.5, "pen": 3, "cutFillPen": {"value": 7},
                                              "a.b": {"c": 1}, "a.b.c": 2}},
                                  {"fields": {"defSegment.zOffset": 0.25}}]}
        self.assertEqual(r.resolve(data, "elementFields[0].fields.defSegment.zOffset"), 0.5)
        self.assertEqual(r.resolve(data, "elementFields[0].fields.pen"), 3)
        self.assertEqual(r.resolve(data, "elementFields[0].fields.cutFillPen.value"), 7)
        self.assertEqual(r.resolve(data, "elementFields[*].fields.defSegment.zOffset"), [0.5, 0.25])
        self.assertEqual(r.resolve(data, "elementFields[0].fields.a.b.c"), 2)  # the longest dotted key first
        with self.assertRaises(KeyError):
            r.resolve(data, "elementFields[0].fields.defSegment.yOffset")

    def test_substitute_keeps_types(self):
        v = {"n": 3, "g": "G-1"}
        self.assertEqual(r.substitute({"a": "${n}", "b": "id ${g}", "c": ["${g}"]}, v), {"a": 3, "b": "id G-1", "c": ["G-1"]})

    def test_expectations_use_saved_values(self):
        fake = FakeArchicad()
        spec = {"steps": [{"command": "CreateWalls", "params": {"wallsData": [{}]},
                           "save": {"w": "elements[0].elementId.guid"},
                           "expect": [{"path": "elements[0].elementId.guid", "eq": "${w}", "name": "eq"},
                                      {"path": "elements[0].elementId.guid", "ne": "G-9999", "name": "ne"},
                                      {"path": "elements[0].elementId.guid", "contains": "${w}", "name": "contains"},
                                      {"path": "elements[0].elementId.guid", "eq": "${missing}", "name": "unknown"}]}]}
        rows = {row["what"]: row for row in r.CheckRun(fake, spec).run()}
        self.assertTrue(rows["eq"]["ok"])
        self.assertTrue(rows["ne"]["ok"])
        self.assertTrue(rows["contains"]["ok"])
        self.assertFalse(rows["unknown"]["ok"])
        self.assertIn("unknown variable", rows["unknown"]["detail"])

    def test_contains_finds_a_text_or_a_list_item(self):
        self.assertTrue(r.compare("railing 12", {"contains": "12"})[0])
        self.assertTrue(r.compare([3, 7, 9], {"contains": 7})[0])
        self.assertTrue(r.compare(["a", "b"], {"contains": "b"})[0])
        self.assertFalse(r.compare([3, 9], {"contains": 7})[0])
        self.assertFalse(r.compare(12, {"contains": 1})[0])
        self.assertFalse(r.compare("12", {"contains": 1})[0])

    def test_count_of_a_saved_list(self):
        self.assertEqual(r.evaluate("count(${a}) + 1", {"a": ["x", "y"]}), 3.0)
        for hostile in ("count(${n})", "count(1)", "len(${a})", "count(${a}, ${a})"):
            with self.assertRaises((ValueError, TypeError)):
                r.evaluate(hostile, {"a": ["x"], "n": 2})

    def test_len_from_an_expression(self):
        run = r.CheckRun(lambda *a, **k: {}, {"steps": []})
        run.variables["before"] = ["a", "b"]
        answer = {"list": [1, 2, 3]}
        self.assertTrue(run._judge({"path": "list", "len": "count(${before}) + 1"}, answer)[0])
        self.assertFalse(run._judge({"path": "list", "len": "count(${before})"}, answer)[0])
        self.assertFalse(run._judge({"path": "list", "len": "count(${missing}) + 1"}, answer)[0])
        self.assertTrue(run._judge({"path": "list", "len": 3}, answer)[0])

    def test_expressions_allow_arithmetic_only(self):
        self.assertAlmostEqual(r.evaluate("(${a} - ${b}) * 2", {"a": 5, "b": 1.5}), 7.0)
        for hostile in ("__import__('os')", "${a}.real", "open('x')", "[1][0]"):
            with self.assertRaises(ValueError):
                r.evaluate(hostile, {"a": 1})

    def _close_project(self, answer: dict, closes: bool) -> dict:
        """close_project.json against an Archicad whose CloseProject answers `answer` and closes its
        project or keeps it; one row per step's expectation, by name."""
        state = {"open": True}

        def send(command, params=None, timeout=None):
            if command == "GetProjectInfo":
                if not state["open"]:
                    return {"__envelopeError__": {"code": 4001, "message": "Invalid program status (no open project)"}}
                return {"isUntitled": True}
            if command == "CloseProject":
                state["open"] = not closes
                return answer
            if command == "API.GetProductInfo":
                return {"version": 30}
            raise AssertionError(command)
        spec = json.loads((CHECK_DIR / "close_project.json").read_text(encoding="utf-8"))
        return {row["step"]: row for row in r.CheckRun(send, spec).run()}

    def test_close_project_passes_when_archicad_closes_its_only_project(self):
        rows = self._close_project({"success": True}, True)
        self.assertTrue(all(row["ok"] for row in rows.values()), rows)
        self.assertEqual(set(rows), {"untitled project before", "close the only project", "what is open now"})

    def test_close_project_fails_on_a_refusal_and_on_a_success_that_did_not_happen(self):
        refused = {"success": False, "error": {"code": -1, "message": "Archicad did not close the project: it is still open."}}
        rows = self._close_project(refused, False)
        self.assertFalse(rows["close the only project"]["ok"], rows)
        self.assertFalse(rows["what is open now"]["ok"], rows)
        rows = self._close_project({"success": True}, False)
        self.assertFalse(rows["what is open now"]["ok"], rows)

    def test_expect_any_names_the_case_that_passed(self):
        spec = {"steps": [{"command": "GetProjectInfo", "creates": False, "expectAny": [
            {"name": "either", "cases": [[{"path": "isUntitled", "eq": False}], [{"path": "isUntitled", "eq": True}]]}]}]}
        (row,) = r.CheckRun(FakeArchicad(), spec).run()
        self.assertTrue(row["ok"])
        self.assertTrue(row["detail"].startswith("case 2:"))

    def test_created_elements_are_deleted_even_after_a_failure(self):
        fake = FakeArchicad()
        spec = {"steps": [{"command": "CreateWalls", "params": {"wallsData": [{}]}},
                          {"command": "Unknown"}]}
        with self.assertRaises(AssertionError):
            r.CheckRun(fake, spec).run()
        self.assertEqual(fake.calls[-1], "DeleteElements")
        self.assertEqual(fake.elements, {})

    def test_elements_of_a_partly_refused_create_are_deleted(self):
        fake = FakeArchicad()
        spec = {"steps": [{"command": "CreateWalls", "params": {"wallsData": [{}, {"refuse": True}, {}]}}]}
        r.CheckRun(fake, spec).run()
        self.assertEqual(fake.calls.count("DeleteElements"), 2)
        self.assertEqual(fake.elements, {})

    def test_refuses_a_real_project(self):
        rows, _ = r.run_checks(FakeArchicad(untitled=False), CHECKS[:1])
        self.assertEqual(len(rows), 1)
        self.assertFalse(rows[0]["ok"])
        self.assertIn("not untitled", rows[0]["detail"])
        self.assertIn("File > New", rows[0]["detail"])  # says how to get a project it runs in

    def test_shows_its_progress_in_the_palette(self):
        fake = FakeArchicad()
        specs = CHECKS[:2]
        r.run_checks(fake, specs)
        counted = [p for p in fake.progress if not p.get("end")]
        self.assertEqual([(p["done"], p["total"]) for p in counted], [(0, 2), (1, 2)])
        self.assertIn(specs[0].stem, counted[0]["text"])
        self.assertEqual(fake.progress[-1], {"end": True})  # the palette gets its buttons back

    def test_the_palettes_stop_button_stops_the_test(self):
        fake = FakeArchicad()
        fake.stop_clicked = True
        with self.assertRaises(r.Stopped):
            r.run_checks(fake, CHECKS[:2])
        self.assertEqual(fake.progress[-1], {"end": True})  # put back also when stopped

    def test_a_tapir_without_the_progress_command_runs_as_before(self):
        class OlderTapir(FakeArchicad):
            def __call__(self, command, params=None, timeout=None):
                if command == "ShowScriptProgress":
                    return {"__envelopeError__": {"code": 4010, "message": "no such command"}}
                return super().__call__(command, params, timeout)
        rows, _ = r.run_checks(OlderTapir(), CHECKS[:1])
        rows_before, _ = r.run_checks(FakeArchicad(), CHECKS[:1])
        self.assertEqual([row["ok"] for row in rows], [row["ok"] for row in rows_before])

    def test_skips_checks_for_newer_tapir(self):
        rows, _ = r.run_checks(FakeArchicad(version="1.5.9"), [c for c in CHECKS if "story_index" in c.name])
        self.assertEqual([row["ok"] for row in rows], [None])

    def test_skips_checks_for_older_archicad(self):
        spec = Path(tempfile.mkdtemp()) / "needs_27.json"
        spec.write_text(json.dumps({"title": "t", "minArchicad": "27", "steps": []}), encoding="utf-8")
        rows, _ = r.run_checks(FakeArchicad(archicad=26), [spec])
        self.assertEqual([row["ok"] for row in rows], [None])
        self.assertIn("needs Archicad 27, running 26", rows[0]["detail"])
        rows, _ = r.run_checks(FakeArchicad(archicad=27), [spec])
        self.assertNotIn("minArchicad", [row["what"] for row in rows])

    def test_skips_a_check_in_a_language_whose_template_lacks_what_it_needs(self):
        spec = Path(tempfile.mkdtemp()) / "railing.json"
        spec.write_text(json.dumps({"title": "t", "skipInLanguage": {"ger": "no rails in the default railing"},
                                    "steps": [{"command": "GetStories", "creates": False,
                                               "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        fake = FakeArchicad(archicad=30)  # answers languageCode GER
        rows, _ = r.run_checks(fake, [spec])
        self.assertEqual([(row["what"], row["ok"]) for row in rows], [("skipInLanguage", None)])
        self.assertEqual(rows[0]["detail"], "skipped in Archicad 30 GER: no rails in the default railing")
        self.assertNotIn("GetStories", fake.calls)

        def english(command, params=None, timeout=None):
            if command == "API.GetProductInfo":
                return {"version": 30, "buildNumber": 7006, "languageCode": "INT"}
            return fake(command, params, timeout)
        rows, _ = r.run_checks(english, [spec])
        self.assertEqual([(row["what"], row["ok"]) for row in rows], [("actStory", True)])

    def test_skipped_in_language(self):
        spec = {"skipInLanguage": {"GER": "why", "AUT": ""}}
        self.assertEqual(r.skipped_in_language(spec, "GER"), "why")
        self.assertEqual(r.skipped_in_language(spec, "aut"), "its template lacks what this check needs")
        self.assertIsNone(r.skipped_in_language(spec, "INT"))
        self.assertIsNone(r.skipped_in_language(spec, ""))  # an Archicad that does not say: run it
        self.assertIsNone(r.skipped_in_language({"skipInLanguage": ["GER"]}, "GER"))  # not the form: run it

    def test_skips_a_check_taken_out_until_its_issue_is_fixed(self):
        spec = Path(tempfile.mkdtemp()) / "crashes.json"
        spec.write_text(json.dumps({"title": "t", "skip": {"issue": 3650, "why": "makes Archicad quit"},
                                    "steps": [{"command": "CreateWalls", "params": {"wallsData": [{}]}}]}),
                        encoding="utf-8")
        fake = FakeArchicad()
        rows, _ = r.run_checks(fake, [spec])
        self.assertEqual([(row["what"], row["ok"]) for row in rows], [("skip", None)])
        self.assertEqual(rows[0]["detail"], "skipped until issue 3650 is fixed: makes Archicad quit")
        self.assertNotIn("CreateWalls", fake.calls)
        self.assertIn("- `crashes.json`: skipped (until issue 3650 is fixed: makes Archicad quit)",
                      r.checks_run(rows, 10000))

    def test_dialogs_close_by_themselves_in_every_check_of_the_runners_archicad(self):
        # A check may turn the auto close off in its teardown: it is on again before the next check.
        folder = Path(tempfile.mkdtemp())
        specs = []
        for n in (1, 2):
            spec = folder / f"c{n}.json"
            spec.write_text(json.dumps({"title": f"c{n}", "steps": [],
                                        "teardown": [{"command": "SetDialogAutoClose", "params": {"enabled": False}}]}),
                            encoding="utf-8")
            specs.append(spec)
        fake = FakeArchicad()
        r.run_checks(fake, specs, close_dialogs=True)
        turned_on = [i for i, c in enumerate(fake.calls) if c == "SetDialogAutoClose"]
        self.assertEqual(len(turned_on), 4)  # on, off (teardown), on, off
        self.assertLess(turned_on[1], turned_on[2])
        # Never in the tester's own Archicad ('check').
        fake = FakeArchicad()
        r.run_checks(fake, specs[:1])
        self.assertEqual(fake.calls.count("SetDialogAutoClose"), 1)  # only the check's own teardown

    def test_the_rows_before_archicad_stopped_answering_are_kept(self):
        # A step times out: the report names that check and step, not only the teardown command that
        # timed out after it, and gives the Tapir version.
        spec = Path(tempfile.mkdtemp()) / "stuck.json"
        spec.write_text(json.dumps({"title": "stuck", "steps": [{"command": "GetStories"}, {"command": "Hang"}],
                                    "teardown": [{"command": "Hang"}]}), encoding="utf-8")
        fake = FakeArchicad()

        def send(command, params=None, timeout=None):
            if command == "Hang":
                raise r.TapirError("no answer for Hang: timed out")
            return fake(command, params, timeout)
        with self.assertRaises(r.TapirError) as raised:
            r.run_checks(send, [spec])
        self.assertEqual(raised.exception.version, "1.7.0")
        self.assertEqual([(row["check"], row["step"], row["what"]) for row in raised.exception.rows],
                         [("stuck", "#2", "connection")])
        self.assertIn("Hang", raised.exception.rows[0]["detail"])

    def _left_behind_specs(self):
        """leaves.json makes a wall it does not delete (creates: false), next.json needs a project without walls."""
        folder = Path(tempfile.mkdtemp())
        leaves = folder / "leaves.json"
        leaves.write_text(json.dumps({"title": "leaves", "requiresEmpty": ["Zone"], "steps": [
            {"command": "CreateWalls", "creates": False, "params": {"wallsData": [{}]}}]}), encoding="utf-8")
        following = folder / "next.json"
        following.write_text(json.dumps({"title": "next", "steps": [
            {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        return leaves, following

    def test_what_a_check_leaves_behind_is_deleted_before_the_next_one(self):
        # #3782: a check left a wall, and every later check stopped at 'scratch project'.
        fake = FakeArchicad()
        rows, _ = r.run_checks(fake, list(self._left_behind_specs()))
        self.assertEqual(fake.elements, {})
        self.assertEqual([(row["file"], row["what"], row["ok"]) for row in rows],
                         [("leaves.json", r.LEFT_BEHIND, None), ("next.json", "actStory", True)])
        self.assertIn("left 1 Wall element(s) behind, which the runner deleted", rows[0]["detail"])
        body = r.comment_body(rows, "30 GER", "2.2.1", "abcdef123")
        self.assertTrue(body.startswith("tapir-test: AC30 GER PASS 1/1 "))
        self.assertIn("2 checks, 1 of 1 rows passed.", body)  # the note is not a skipped row
        self.assertIn("- `leaves.json`: 0 of 0 rows passed; it left 1 Wall element(s) behind", body)
        self.assertIn("| leaves | - | `left behind` | note |", r.report(rows, "30", "2.2.1", "abcdef123"))

    def _closing_specs(self):
        """closes.json closes the project, as CloseProject does with Archicad's only project on Windows;
        next.json needs an untitled project without walls."""
        folder = Path(tempfile.mkdtemp())
        closes = folder / "closes.json"
        closes.write_text(json.dumps({"title": "closes", "requiresEmpty": [], "steps": [
            {"command": "CloseProject", "creates": False}]}), encoding="utf-8")
        following = folder / "next.json"
        following.write_text(json.dumps({"title": "next", "steps": [
            {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        return closes, following

    def _closing_archicad(self, new_project_works=True):
        fake = FakeArchicad()
        fake.open = True

        def send(command, params=None, timeout=None):
            if command == "CloseProject":
                fake.open = False
                fake.elements.clear()
                return {"success": True}
            if command == "NewProject":
                fake.calls.append(command)
                if not new_project_works:
                    return {"success": False, "error": {"code": -2130313114, "message": "refused"}}
                fake.open = True
                fake._new("Wall")  # the New Project template's own element: it stays
                return {"success": True}
            if not fake.open and command not in ("GetAddOnVersion", "API.GetProductInfo", "SetDialogAutoClose"):
                fake.calls.append(command)
                return {"__envelopeError__": {"code": 4001, "message": "Invalid program status (no open project)"}}
            return fake(command, params, timeout)
        return fake, send

    def test_a_check_that_closes_the_project_does_not_stop_the_checks_after_it(self):
        # CloseProject closed the only project in Archicad 28 and 30 GER on Windows, and about 600 of 650
        # checks of the combined build #3761 and of main's baseline stopped at 'scratch project'.
        fake, send = self._closing_archicad()
        rows, _ = r.run_checks(send, list(self._closing_specs()))
        self.assertEqual([(row["file"], row["what"], row["ok"]) for row in rows],
                         [("closes.json", r.PROJECT_CLOSED, None), ("next.json", "scratch project", False)])
        self.assertIn("opened a new, untitled one with NewProject", rows[0]["detail"])
        # The new project's template brought a wall: it stays, and next.json names it rather than a closed project.
        self.assertEqual(len(fake.elements), 1)
        self.assertNotIn("DeleteElements", fake.calls)
        self.assertEqual(rows[1]["detail"], "the project already contains 1 Wall element(s)")
        body = r.comment_body(rows, "30 GER", "2.2.1", "abcdef123")
        self.assertIn("2 checks, 0 of 1 rows passed;", body)  # the note is not a skipped row
        self.assertIn("- `closes.json`: 0 of 0 rows passed; it closed the runner's project", body)
        self.assertIn("| closes | - | `project closed` | note |", r.report(rows, "30", "2.2.1", "abcdef123"))

    def test_the_checks_after_it_run_in_the_new_project(self):
        fake, send = self._closing_archicad()

        def empty_template(command, params=None, timeout=None):
            answer = send(command, params, timeout)
            if command == "NewProject":
                fake.elements.clear()
            return answer
        rows, _ = r.run_checks(empty_template, list(self._closing_specs()))
        self.assertEqual([(row["what"], row["ok"]) for row in rows], [(r.PROJECT_CLOSED, None), ("actStory", True)])

    def test_no_open_project_is_not_called_a_saved_one(self):
        fake, send = self._closing_archicad(new_project_works=False)
        rows, _ = r.run_checks(send, list(self._closing_specs()))
        self.assertIn("NewProject did not open a new, untitled one", rows[0]["detail"])
        self.assertIn("refused", rows[0]["detail"])
        self.assertEqual((rows[1]["what"], rows[1]["ok"]), ("scratch project", False))
        self.assertTrue(rows[1]["detail"].startswith("no project is open in Archicad (Invalid program status"))
        self.assertNotIn("saved", rows[1]["detail"])

    def test_a_runner_started_archicad_is_started_again_when_no_new_project_opens(self):
        fake, send = self._closing_archicad(new_project_works=False)
        closes, following = self._closing_specs()
        with self.assertRaises(r.ProjectGone) as caught:
            r.run_checks(send, [closes, following], runner_started=True)
        exc = caught.exception
        self.assertEqual(exc.file, "closes.json")
        self.assertEqual([(row["what"], row["ok"]) for row in exc.rows], [(r.PROJECT_CLOSED, None)])
        self.assertIn("the runner starts Archicad again for the checks after it", exc.rows[0]["detail"])
        # the last check closing it raises nothing: nothing is left to run
        rows, _ = r.run_checks(self._closing_archicad(new_project_works=False)[1], [closes], runner_started=True)
        self.assertEqual([(row["what"], row["ok"]) for row in rows], [(r.PROJECT_CLOSED, None)])

    def test_the_templates_elements_a_check_needs_gone_are_deleted_in_the_runners_archicad(self):
        # The German example templates hold Labels and Lines: every check that needs none stopped at 'scratch project'.
        folder = Path(tempfile.mkdtemp())
        labels = folder / "labels.json"
        labels.write_text(json.dumps({"title": "labels", "requiresEmpty": ["Label"], "steps": [
            {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        walls = folder / "walls.json"
        walls.write_text(json.dumps({"title": "walls", "steps": [
            {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        fake = FakeArchicad()
        for _ in range(5):
            fake._new("Label")
        fake._new("Line")
        rows, _ = r.run_checks(fake, [walls, labels], runner_started=True)
        self.assertEqual([(row["file"], row["what"], row["ok"]) for row in rows],
                         [("walls.json", "actStory", True), ("labels.json", r.TEMPLATE_CLEARED, None),
                          ("labels.json", "actStory", True)])
        self.assertIn("held 5 Label element(s)", rows[1]["detail"])
        self.assertEqual([e["kind"] for e in fake.elements.values()], ["Line"])  # only what a check needs gone
        body = r.comment_body(rows, "26 GER", "2.2.1", "abcdef123")
        self.assertIn("2 checks, 2 of 2 rows passed.", body)
        # In the tester's own Archicad nothing of the project is deleted: the check stops instead.
        fake = FakeArchicad()
        fake._new("Label")
        rows, _ = r.run_checks(fake, [labels])
        self.assertEqual((rows[0]["what"], rows[0]["ok"]), ("scratch project", False))
        self.assertEqual(len(fake.elements), 1)

    def test_a_check_that_needs_mep_is_skipped_without_it_in_the_license(self):
        folder = Path(tempfile.mkdtemp())
        mep = folder / "mep.json"
        mep.write_text(json.dumps({"title": "mep", "steps": [
            {"command": "CreateMEPRoutingElements", "params": {}, "expect": [{"path": "elements", "exists": True}]}]}),
            encoding="utf-8")
        refusal = folder / "refusal.json"
        refusal.write_text(json.dumps({"title": "refusal", "requiresDomain": [], "steps": [
            {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        plain = folder / "plain.json"
        plain.write_text(json.dumps({"title": "plain", "steps": [
            {"command": "GetStories", "creates": False, "expect": [{"path": "actStory", "eq": 0}]}]}), encoding="utf-8")
        for domains, skipped in ((["Architecture"], True), (["Architecture", "MEP"], False), (None, False)):
            fake = FakeArchicad()

            def send(command, params=None, timeout=None, fake=fake, domains=domains):
                if command == "GetProductVersionInfo":
                    fake.calls.append(command)
                    return {} if domains is None else {"availableDomains": domains}
                if command == "CreateMEPRoutingElements":
                    fake.calls.append(command)
                    return {"elements": []}
                return fake(command, params, timeout)
            rows, _ = r.run_checks(send, [plain, mep, refusal, mep])
            whats = [(row["file"], row["what"], row["ok"]) for row in rows]
            if skipped:
                self.assertEqual(whats, [("plain.json", "actStory", True), ("mep.json", "requiresDomain", None),
                                         ("refusal.json", "actStory", True), ("mep.json", "requiresDomain", None)])
                self.assertIn("needs the MEP domain", rows[1]["detail"])
                self.assertNotIn("CreateMEPRoutingElements", fake.calls)
            else:
                self.assertNotIn("requiresDomain", [w[1] for w in whats])
                self.assertIn("CreateMEPRoutingElements", fake.calls)
            self.assertEqual(fake.calls.count("GetProductVersionInfo"), 1)  # read once, when a check first needs it

    def test_needed_domains(self):
        self.assertEqual(r.needed_domains({"steps": [{"command": "GetStories"}]}), [])
        self.assertEqual(r.needed_domains({"steps": [{"command": "GetStories"}],
                                           "teardown": [{"command": "ModifyMEPPreferenceTables"}]}), ["MEP"])
        self.assertEqual(r.needed_domains({"requiresDomain": "MEP", "steps": []}), ["MEP"])
        self.assertEqual(r.needed_domains({"requiresDomain": [], "steps": [{"command": "CreateMEPElements"}]}), [])

    def test_left_behind_zones_go_before_walls(self):
        fake = FakeArchicad()
        fake._new("Wall")
        fake._new("Zone")
        deleted = []

        def send(command, params=None, timeout=None):
            if command == "DeleteElements":
                deleted.append(fake.elements[params["elements"][0]["elementId"]["guid"]]["kind"])
            return fake(command, params, timeout)
        note, remaining = r.clear_left_behind(send, ["Wall", "Zone"], set())
        self.assertEqual(deleted, ["Zone", "Wall"])
        self.assertEqual((remaining, fake.elements), (set(), {}))
        self.assertIn("1 Wall, 1 Zone element(s)", note)

    def test_locked_elements_left_behind_are_unlocked_and_deleted(self):
        # A check that locked two walls and failed before unlocking them stopped 96 later checks of a combined
        # build at 'scratch project'.
        fake = FakeArchicad()
        fake._new("Wall", locked=True)
        fake._new("Zone")
        note, remaining = r.clear_left_behind(fake, ["Wall", "Zone"], set())
        self.assertEqual((remaining, fake.elements), (set(), {}))
        self.assertIn("which the runner unlocked and deleted before the next check", note)
        self.assertEqual(fake.calls.count("UnlockElements"), 1)

    def test_nothing_is_unlocked_when_every_delete_works(self):
        fake = FakeArchicad()
        fake._new("Wall")
        note, _ = r.clear_left_behind(fake, ["Wall"], set())
        self.assertNotIn("UnlockElements", fake.calls)
        self.assertIn("which the runner deleted before", note)

    def test_the_elements_of_the_template_stay(self):
        fake = FakeArchicad()
        fake._new("Wall")  # in the project before the run: the template's, never deleted
        rows, _ = r.run_checks(fake, list(self._left_behind_specs()))
        self.assertEqual(len(fake.elements), 1)
        self.assertIn("left 1 Wall", rows[0]["detail"])
        self.assertEqual((rows[1]["what"], rows[1]["detail"]),
                         ("scratch project", "the project already contains 1 Wall element(s)"))
        leaves, _ = self._left_behind_specs()
        # In a saved project nothing runs and nothing is deleted.
        fake = FakeArchicad(untitled=False)
        fake._new("Wall")
        r.run_checks(fake, [leaves])
        self.assertNotIn("DeleteElements", fake.calls)

    def test_an_element_the_runner_cannot_delete_names_the_check_that_left_it(self):
        fake = FakeArchicad()

        def send(command, params=None, timeout=None):
            if command == "DeleteElements":
                return {"executionResults": [{"success": False, "error": {"code": -2130313113, "message": "locked"}}]}
            return fake(command, params, timeout)
        rows, _ = r.run_checks(send, list(self._left_behind_specs()))
        self.assertIn("could not delete 1 of them", rows[0]["detail"])
        self.assertIn("locked", rows[0]["detail"])
        self.assertEqual((rows[1]["what"], rows[1]["ok"]), ("scratch project", False))
        self.assertIn("(left behind by leaves.json)", rows[1]["detail"])

    def test_report_first_line_is_machine_readable(self):
        rows = [{"check": "c", "step": "s", "what": "w", "ok": True, "detail": "d"},
                {"check": "c", "step": "s", "what": "w", "ok": None, "detail": "skipped"}]
        first = r.report(rows, "28", "1.7.0", "abcdef123").splitlines()[0]
        self.assertEqual(first, "tapir-test: AC28 PASS 1/1 build abcdef1 tapir 1.7.0")
        self.assertEqual(r.archicad_label(FakeArchicad()), "28 GER")
        self.assertTrue(r.report(rows, r.archicad_label(FakeArchicad()), "1.7.0", "abcdef123")
                        .startswith("tapir-test: AC28 GER PASS 1/1 "))


class ChecksTest(unittest.TestCase):
    def run_all(self, fake):
        rows, _ = r.run_checks(fake, CHECKS)
        return rows

    def test_every_check_passes_on_the_fixed_behaviour(self):
        rows = self.run_all(FakeArchicad(fixed=True))
        failed = [f"{x['check']} / {x['step']} / {x['what']}: {x['detail']}" for x in rows if x["ok"] is False]
        self.assertEqual(failed, [])
        self.assertGreater(len(rows), 40)

    def test_checks_catch_the_unfixed_behaviour(self):
        rows = self.run_all(FakeArchicad(fixed=False))
        failing = {x["check"] for x in rows if x["ok"] is False}
        self.assertEqual(failing, {"DeleteElements with a nonexistent guid (#749)", "CreateStairs honours treadDepth (#425)"})

    def test_checks_leave_no_elements_behind(self):
        fake = FakeArchicad(fixed=True)
        self.run_all(fake)
        self.assertEqual(fake.elements, {})


if __name__ == "__main__":
    unittest.main()
