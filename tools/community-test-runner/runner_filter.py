"""What the filters above the window's list show (runner_gui): a search over number and title, one label and
one state, which combine. They need no window and no GitHub request: they read the rows of r.pull_rows. They
only choose what is listed, never what an automatic pass tests.
"""
from __future__ import annotations

import re

NO_FILTER = {"text": "", "label": "", "state": ""}
SETTING = "listFilter"  # the filters in the configuration, for the next start

# Whatever its test says, a pull request with one of these is not merged until a person takes the label off.
HOLDING_LABELS = ("needs-maintainer", "do-not-merge")
# The states of the State filter: the name kept in the configuration, and what the window says.
STATES = (("ready", "Ready to test"), ("try", "To try by hand"), ("failed", "Failed"), ("passed", "Passed"),
          ("nobuild", "Build missing"), ("held", "Held, no merge yet"))

# A result as r.last_result writes it: "AC30 INT PASS 12/12 ..." or "tried AC29 INT WORKS ...".
RESULT = re.compile(r"(tried )?AC(\d+(?: [A-Za-z_-]{2,8})?) (PASS|FAIL|WORKS|PROBLEM)\b")
OLDER = "(older commit)"


def labels_of(row: dict) -> list[str]:
    """The row's labels, what decides about a test or a merge first, so a narrow column still shows it."""
    names = [name for name in (row.get("labels") or "").split(",") if name and name != "-"]
    first = (*HOLDING_LABELS, "needs-test", "needs-try")
    return sorted(names, key=lambda name: (first.index(name) if name in first else len(first), name.casefold()))


def labels_text(row: dict) -> str:
    """The Labels column."""
    return ", ".join(labels_of(row)) or "-"


def label_choices(rows: list[dict], chosen: str = "") -> list[str]:
    """The labels to choose from: those in the list, and the chosen one also when no row has it any more."""
    return sorted({name for row in rows for name in labels_of(row)} | ({chosen} if chosen else set()), key=str.casefold)


def verdicts(row: dict) -> tuple[set[str], set[str]]:
    """What the tests, and the tries by hand, say about the newest commit: the last result per Archicad."""
    tests: dict[str, str] = {}
    tries: dict[str, str] = {}
    for text in row.get("results") or []:
        found = RESULT.match(text)
        if found and not text.endswith(OLDER):
            (tries if found[1] else tests)[found[2]] = found[3]
    return set(tests.values()), set(tries.values())


def states_of(row: dict, test_label: str = "needs-test") -> set[str]:
    """The states a row is in, by name (STATES). It can be in several, as passed and held; one that is held is
    in neither of the two lists of work to do. Until its details are read only its labels are known."""
    held = any(name in HOLDING_LABELS for name in labels_of(row))
    states = {"held"} if held else set()
    if row.get("builds") is None:
        return states
    tests, tries = verdicts(row)
    if "FAIL" in tests or "PROBLEM" in tries:
        states.add("failed")
    elif tests or tries:
        states.add("passed")
    if not row["builds"]:
        states.add("nobuild")
    elif row.get("testable") and not held:
        if test_label in labels_of(row) and not tests:
            states.add("ready")
        if row.get("try") and not tries:
            states.add("try")
    return states


def clean(saved) -> dict:
    """The filters as kept in the configuration; what cannot be read there filters nothing."""
    saved = saved if isinstance(saved, dict) else {}
    found = {name: value if isinstance(value := saved.get(name), str) else "" for name in NO_FILTER}
    if found["state"] not in dict(STATES):
        found["state"] = ""
    return found


def active(filters: dict) -> bool:
    return bool(filters["text"].strip() or filters["label"] or filters["state"])


def matches(row: dict, filters: dict, test_label: str = "needs-test") -> bool:
    """Whether the filters show a row: every word of the search is in its number or title ("#12" is a number
    that starts with 12), it has the label, and it is in the state."""
    title, number = row["title"].casefold(), str(row["number"])
    for word in filters["text"].casefold().split():
        if not (("#" + number).startswith(word) if word.startswith("#") else word in number) and word not in title:
            return False
    if filters["label"] and filters["label"] not in labels_of(row):
        return False
    return not filters["state"] or filters["state"] in states_of(row, test_label)


def count_text(visible: int, total: int, filtered: bool) -> str:
    """The count next to the filters."""
    if not total:
        return ""
    return f"{visible} of {total} shown" if filtered else f"All {total} shown"


def keep_details(old: dict | None, new: dict) -> dict:
    """A row that is read again keeps its checks, builds and results until the new ones arrive, so a refresh
    does not take it out of a filtered list, and out of the selection, for a moment."""
    if old is None or old.get("builds") is None or new.get("builds") is not None:
        return new
    return {**old, **{name: new[name] for name in ("title", "branch", "labels", "testable", "try")}}
