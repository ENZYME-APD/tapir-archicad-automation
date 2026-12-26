""" A script's window in English or in the language of Archicad.

The texts are written in English in the code and looked up in a table per language:

    from utilities.i18n import Translator, pick_language

    _ = Translator()
    ...
    label = _("Read {count} pen(s).", count=3)
    ...
    GERMAN = {"Read {count} pen(s).": "{count} Stift(e) gelesen."}
    _.add("de", GERMAN)

    if __name__ == "__main__":
        _.language = pick_language(saved_choice)

A text the table of the language has no entry for is shown in English and kept in Translator.missing, so a
script can print what is still untranslated (an English text changed without its translation, for one).
"""

GERMAN_LANGUAGE_CODES = ("GER", "AUT", "CHE")


class Translator:
    """ Called with an English text (and its {placeholders} as keywords): the text in the chosen language. """

    def __init__(self, language: str = "en"):
        self.language = language
        self.tables: dict[str, dict[str, str]] = {}
        self.missing: set[str] = set()

    def add(self, language: str, table: dict[str, str]) -> None:
        """ Adds the translations of table (English text -> text in language). """
        self.tables.setdefault(language, {}).update(table)

    def __call__(self, text: str, **values) -> str:
        table = self.tables.get(self.language)
        if table is not None:
            translated = table.get(text)
            if translated is None:
                self.missing.add(text)
            else:
                text = translated
        return text.format(**values) if values else text


def archicad_language(default: str = "en") -> str:
    """ "de" for a German, Austrian or Swiss Archicad (the languageCode of GetProductInfo), else default, also
    when Archicad cannot be asked. """
    from utilities.archicad import ArchicadError, run_command  # here, so the module loads without Archicad
    try:
        code = str(run_command("GetProductInfo").get("languageCode") or "")
    except ArchicadError:
        return default
    return "de" if code.upper()[:3] in GERMAN_LANGUAGE_CODES else default


def pick_language(saved: str | None = None, supported: tuple[str, ...] = ("en", "de")) -> str:
    """ The language the user saved, when the script has it; else ("auto", None, ...) the language of Archicad. """
    if saved in supported:
        return saved
    return archicad_language()
