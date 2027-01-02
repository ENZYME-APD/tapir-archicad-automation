""" The texts of a script in the language chosen in Tapir > Settings > Language (#4694).

A script writes its texts in English and gives the other languages as dictionaries keyed by the English text,
one per Archicad language code (FRA, GER, SPA, ITA, CHI, JPN, ...):

    from utilities.language import _, add_translations

    add_translations("FRA", {
        "Rename": "Renommer",
        "{count} views renamed": "{count} vues renommées",
    })
    add_translations("GER", {
        "Rename": "Umbenennen",
        "{count} views renamed": "{count} Ansichten umbenannt",
    })

    button = ttk.Button(frame, text=_("Rename"))
    status = _("{count} views renamed", count=len(renamed))

The language is the one the Tapir palette gives every script it starts, in the environment variable
TAPIR_LANGUAGE (INT for English). A script started some other way (from a terminal) has none and is in
English, unless it calls set_language, e.g. with the languageCode of GetProductInfo. A text that has no
translation in the language, or whose translation does not have the placeholders of the English text, is
shown in English: a script never fails because of a translation.
"""

import os
import re

ENGLISH = "INT"

# Archicad language codes that read the texts of another language.
_ALIASES = {"AUT": "GER"}

_translations: dict[str, dict[str, str]] = {}
_language: str | None = None


def _normalize(code: str | None) -> str:
    code = (code or "").strip().upper()
    code = _ALIASES.get(code, code)
    return code if re.fullmatch(r"[A-Z]{3}", code) else ENGLISH


def tapir_language() -> str:
    """ The language Tapir gave the script (TAPIR_LANGUAGE), e.g. "FRA"; "" when it was not started by Tapir. """
    value = os.environ.get("TAPIR_LANGUAGE", "").strip()
    return _normalize(value) if value else ""


def language() -> str:
    """ The language of the texts: the one set with set_language, else Tapir's, else English ("INT"). """
    if _language is not None:
        return _language
    return tapir_language() or ENGLISH


def set_language(code: str | None) -> None:
    """ Shows the texts in that language from now on (an Archicad language code; None: back to Tapir's). """
    global _language
    _language = None if code is None else _normalize(code)


def add_translations(code: str, texts: dict[str, str]) -> None:
    """ Adds the texts of one language, keyed by the English text. Can be called more than once per language. """
    _translations.setdefault(_normalize(code), {}).update(texts)


def _placeholders(text: str) -> list[str]:
    return sorted(re.findall(r"\{([^{}]*)\}", text.replace("{{", "").replace("}}", "")))


def _(text: str, **values) -> str:
    """ The text in the script's language, else in English, with its {placeholders} filled from values. """
    translated = _translations.get(language(), {}).get(text)
    if translated and _placeholders(translated) == _placeholders(text):
        try:
            return translated.format(**values) if values else translated
        except (KeyError, IndexError, ValueError):
            pass
    return text.format(**values) if values else text


def check_translations() -> list[str]:
    """ The translations whose placeholders differ from their English text, as "CODE: text" (for tests). """
    problems = []
    for code, texts in sorted(_translations.items()):
        for english, translated in texts.items():
            if _placeholders(english) != _placeholders(translated):
                problems.append(f"{code}: {english}")
    return problems
