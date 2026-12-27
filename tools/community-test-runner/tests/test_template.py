"""The template the runner opens: the stock template in any language, never a special one (a German Archicad 30
got a special template, and nearly every element failed with APIERR_BADINDEX, #3709 #3718), and its name under
every posted result."""
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import runner_windows as rw  # noqa: E402
import tapir_test_runner as r  # noqa: E402

ROWS = [{"check": "a", "step": "s", "what": "x", "ok": True, "detail": "d", "file": "a.json"}]


class StockTemplateTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.folder = Path(self.tmp.name) / "Archicad 30"
        (self.folder / "Grundeinstellungen" / "Archicad").mkdir(parents=True)
        (self.folder / "Archicad.exe").write_bytes(b"")

    def templates(self, *names: str) -> None:
        for name in names:
            (self.folder / "Grundeinstellungen" / "Archicad" / name).write_bytes(b"")

    def pick(self) -> str:
        return Path(rw.stock_template(self.folder)).name

    def test_a_german_stock_template_before_a_shorter_special_one(self):
        self.templates("MEP.tpl", "02 Archicad Vorlage Landschaft.tpl", "01 Archicad Vorlage.tpl")
        self.assertEqual(self.pick(), "01 Archicad Vorlage.tpl")

    def test_graphisoft_order_before_name_length(self):
        self.templates("Archicad 30 Template - MEP.tpl", "Archicad 30 Template.tpl")
        self.assertEqual(self.pick(), "Archicad 30 Template.tpl")
        self.templates("00 Archicad INT Template extended.tpl", "05 Template.tpl")
        self.assertEqual(self.pick(), "00 Archicad INT Template extended.tpl")

    def test_french_and_none(self):
        self.assertEqual(rw.stock_template(self.folder), "")
        self.templates("Paysage.tpl", "Archicad 30 Modèle.tpl")
        self.assertEqual(self.pick(), "Archicad 30 Modèle.tpl")

    def config(self, template: str) -> dict:
        path = Path(self.tmp.name) / "runner.json"
        ac = {"version": "30", "archicadExe": str(self.folder / "Archicad.exe"), "blankTemplate": template}
        path.write_text(json.dumps({"archicads": [ac]}), encoding="utf-8")
        with mock.patch.object(r, "MACOS", False):
            return r.load_config(path)["archicads"][0]

    def test_an_older_runner_s_pick_follows_the_new_rule(self):
        self.templates("MEP.tpl", "01 Archicad Vorlage.tpl")
        old = str(self.folder / "Grundeinstellungen" / "Archicad" / "MEP.tpl")
        self.assertEqual(Path(self.config(old)["blankTemplate"]).name, "01 Archicad Vorlage.tpl")
        self.assertEqual(Path(self.config("")["blankTemplate"]).name, "01 Archicad Vorlage.tpl")

    def test_a_template_of_the_tester_s_own_stays(self):
        self.templates("01 Archicad Vorlage.tpl", "MEP.tpl", "02 Archicad Vorlage Landschaft.tpl")
        own = Path(self.tmp.name) / "Office" / "Büro.tpl"
        own.parent.mkdir()
        own.write_bytes(b"")
        own = str(own)
        self.assertEqual(self.config(own)["blankTemplate"], own)
        chosen = str(self.folder / "Grundeinstellungen" / "Archicad" / "02 Archicad Vorlage Landschaft.tpl")
        self.assertEqual(self.config(chosen)["blankTemplate"], chosen)  # another of the folder, chosen by a person

    def test_a_template_that_is_gone_follows_the_stock_one(self):
        self.templates("01 Archicad Vorlage.tpl")
        gone = str(Path(self.tmp.name) / "Office" / "Büro alt.tpl")
        self.assertEqual(Path(self.config(gone)["blankTemplate"]).name, "01 Archicad Vorlage.tpl")


class SetupTemplateTest(unittest.TestCase):
    """Settings prints the template it finds; runner.json must not keep another one without asking (#3786)."""

    def setUp(self):
        import runner_setup
        self.setup = runner_setup
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.folder = Path(self.tmp.name) / "Archicad 30"
        self.defaults = self.folder / "Grundeinstellungen" / "Archicad"
        self.defaults.mkdir(parents=True)
        (self.folder / "Archicad.exe").write_bytes(b"")
        for name in ("01 Archicad Vorlage.tpl", "MEP.tpl", "GA-TPL-Arbeitsstand.tpl"):
            (self.defaults / name).write_bytes(b"")
        self.found = str(self.defaults / "01 Archicad Vorlage.tpl")
        self.ac = {"version": "30", "archicadExe": str(self.folder / "Archicad.exe"), "blankTemplate": self.found}

    def pick(self, stored: str, answer: str | None = None, yes: bool = False) -> str:
        answers = iter([answer] if answer is not None else [])
        with mock.patch.object(r, "MACOS", False), mock.patch("builtins.input", lambda _: next(answers)), \
                mock.patch("builtins.print"):
            return self.setup.pick_template(dict(self.ac), stored, yes)

    def test_nothing_saved_or_the_same_takes_the_found_one(self):
        self.assertEqual(self.pick(""), self.found)
        self.assertEqual(self.pick(self.found), self.found)

    def test_a_template_that_is_gone_is_replaced_without_a_question(self):
        self.assertEqual(self.pick(str(self.defaults / "Archicad 29 Vorlage.tpl")), self.found)

    def test_the_runner_s_older_pick_is_replaced_without_a_question(self):
        self.assertEqual(self.pick(str(self.defaults / "MEP.tpl")), self.found)

    def test_another_template_is_asked_about_with_the_found_one_first(self):
        other = str(self.defaults / "GA-TPL-Arbeitsstand.tpl")
        self.assertEqual(self.pick(other, ""), self.found)  # Enter takes the default: the one found
        self.assertEqual(self.pick(other, "y"), self.found)
        self.assertEqual(self.pick(other, "n"), other)

    def test_unattended_setup_keeps_a_person_s_choice(self):
        other = str(self.defaults / "GA-TPL-Arbeitsstand.tpl")
        self.assertEqual(self.pick(other, yes=True), other)
        self.assertEqual(self.pick(str(self.defaults / "gone.tpl"), yes=True), self.found)


class TemplateInResultTest(unittest.TestCase):
    def test_the_result_names_the_template_and_keeps_its_first_line(self):
        body = r.comment_body(ROWS, "30 GER", "2.2.1", "a" * 40, template="01 Archicad Vorlage.tpl")
        self.assertEqual(body.splitlines()[0], f"{r.RESULT_MARKER} AC30 GER PASS 1/1 build aaaaaaa tapir 2.2.1")
        self.assertIn("opened from the template 01 Archicad Vorlage.tpl.", body.splitlines()[-1])
        member = r.member_comment(ROWS, "30 GER", "2.2.1", "b" * 40, 7, "c" * 40, 2, "01 Archicad Vorlage.tpl")
        self.assertIn("01 Archicad Vorlage.tpl", member.splitlines()[-1])

    def test_without_a_template_the_line_is_as_before(self):
        self.assertNotIn("template", r.report(ROWS, "30", "2.2.1", "a" * 40).splitlines()[-1])

    def test_a_long_result_names_it_too(self):
        rows = ROWS * 400
        body = r.comment_body(rows, "30", "2.2.1", "a" * 40, limit=2000, template="T.tpl")
        self.assertIn("template T.tpl.", body.splitlines()[-1])


if __name__ == "__main__":
    unittest.main()
