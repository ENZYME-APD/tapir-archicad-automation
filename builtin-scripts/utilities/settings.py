""" Where scripts keep their settings: Documents/Tapir, next to Tapir's own config.json.

    from utilities.settings import read_json, settings_folder, write_json

    SETTINGS = settings_folder() / "MyScript.json"
    options = read_json(SETTINGS)       # {} the first time
    write_json(SETTINGS, {**options, "language": "de"})
"""

import json
from pathlib import Path


def settings_folder() -> Path:
    """ Documents/Tapir (the home folder's Tapir when there is no Documents folder), where Tapir keeps its own
    config.json as well. The folder is not made here; write_json makes it. """
    documents = Path.home() / "Documents"
    return (documents if documents.is_dir() else Path.home()) / "Tapir"


def read_json(path: str | Path) -> dict:
    """ The JSON object saved in path; {} when the file is missing or unreadable, or holds no object. """
    try:
        with open(path, encoding="utf-8") as file:
            data = json.load(file)
    except (OSError, ValueError):
        return {}
    return data if isinstance(data, dict) else {}


def write_json(path: str | Path, data) -> bool:
    """ Saves data to path as JSON (non-ASCII letters as they are), making its folder. False, with the reason
    printed to the palette's output, when it cannot be saved. """
    path = Path(path)
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "w", encoding="utf-8") as file:
            json.dump(data, file, indent=1, ensure_ascii=False)
    except OSError as e:
        print(f"Cannot save {path}: {e}")
        return False
    return True
