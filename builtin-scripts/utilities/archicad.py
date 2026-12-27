""" Calls into the Archicad instance the Tapir palette started the script for.

The palette passes --port (and --host) on the command line; aclib reads them,
so every call here goes to that same Archicad, even with several running.
Unlike the aclib functions, these raise ArchicadError instead of printing and
returning None, so a script can show one clear message in its window.
"""

import json
import urllib.error
import urllib.request

import aclib

Guid = dict  # {"guid": "..."}
ElementId = dict  # {"elementId": {"guid": "..."}}


class ArchicadError(Exception):
    pass


def _error_text(error) -> str:
    if isinstance(error, dict):
        message = error.get("message") or "Unknown error"
        code = error.get("code")
        return f"{message} (code {code})" if code is not None else message
    return str(error)


def is_alive() -> bool:
    try:
        result = aclib.RunCommand("API.IsAlive", {})
    except (urllib.error.URLError, ConnectionError, OSError):
        return False
    # a succeeded answer means Archicad is there; only an explicit false says otherwise
    return result is not None and result.get("isAlive", True) is not False


def run_command(command: str, parameters: dict | None = None) -> dict:
    """ Runs an official Archicad JSON command ("API." is added when missing). """
    if not command.startswith("API."):
        command = "API." + command
    try:
        result = aclib.RunCommand(command, parameters or {})
    except (urllib.error.URLError, ConnectionError, OSError) as e:
        raise ArchicadError(f"Cannot reach Archicad on port {aclib.port}: {e}") from e
    if result is None:
        raise ArchicadError(f"{command} failed. See the palette output for the details.")
    return result


def run_tapir(command: str, parameters: dict | None = None) -> dict:
    """ Runs a Tapir Add-On command. """
    result = run_command("API.ExecuteAddOnCommand", {
        "addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": command},
        "addOnCommandParameters": parameters or {},
    })
    response = result.get("addOnCommandResponse")
    if response is None:
        raise ArchicadError(f"{command} returned no response.")
    if "error" in response:
        raise ArchicadError(f"{command}: {_error_text(response['error'])}")
    return response


def item_errors(items: list[dict]) -> list[str]:
    """ The error messages of the failed items of a per-item command result. """
    return [_error_text(item["error"]) for item in items if isinstance(item, dict) and "error" in item]


def select_elements(element_ids: list[ElementId]) -> None:
    """ Makes the given elements the selection in Archicad (the rest is deselected). """
    current = run_tapir("GetSelectedElements").get("elements", [])
    wanted = {e["elementId"]["guid"] for e in element_ids}
    run_tapir("ChangeSelectionOfElements", {
        "removeElementsFromSelection": [e for e in current if e["elementId"]["guid"] not in wanted],
        "addElementsToSelection": element_ids,
    })


BATCH_SIZE = 1000


def batched(items: list, size: int = BATCH_SIZE):
    """ The items in slices of size, so one call does not get too large on big projects. """
    for start in range(0, len(items), size):
        yield items[start:start + size]


_details_fields_supported = True


def get_details_of_elements(elements: list[ElementId], fields: list[str]) -> list[dict]:
    """ GetDetailsOfElements limited to the given fields, which skips the costly
    ones (floorPlanPolygons) the script does not need. Add-Ons before 1.5.9 do
    not know the fields parameter and reject the call; they get the plain one. """
    global _details_fields_supported
    details = []
    for chunk in batched(elements):
        if _details_fields_supported:
            try:
                details += run_tapir("GetDetailsOfElements", {"elements": chunk, "fields": fields}).get("detailsOfElements", [])
                continue
            except ArchicadError:
                _details_fields_supported = False
        details += run_tapir("GetDetailsOfElements", {"elements": chunk}).get("detailsOfElements", [])
    return details


def get_story_names() -> dict[int, str]:
    """ The story names by floor index. """
    stories = run_tapir("GetStories").get("stories", [])
    return {s["index"]: s.get("name") or f"Story {s['index']}" for s in stories}


def _without_sub_element_objects(elements: list[ElementId], filters: list[str]) -> list[ElementId]:
    """ GetAllElements also lists the objects that belong to another element (zone stamps, the
    parts of a stair or railing) as Object elements; GetElementsByType leaves them out unless
    asked to. They are dropped here, so a script only sees what the user placed. Add-Ons that
    do not know the IncludeSubElemObjects filter get the list unchanged. """
    try:
        owned = run_tapir("GetElementsByType", {"elementType": "Object", "filters": filters + ["IncludeSubElemObjects"]})
        placed = run_tapir("GetElementsByType", {"elementType": "Object", **({"filters": filters} if filters else {})})
    except ArchicadError:
        return elements
    sub_elements = ({e["elementId"]["guid"] for e in owned.get("elements", [])}
                    - {e["elementId"]["guid"] for e in placed.get("elements", [])})
    return [e for e in elements if e["elementId"]["guid"] not in sub_elements]


def get_elements(scope: str, element_types: list[str] | None = None, filters: list[str] | None = None) -> list[ElementId]:
    """ The elements of the given types (all types when None) in the scope:
    "selection", "story" (the current story) or "project". The filters are not
    applied to the selection. A type the Add-On does not know is skipped. """
    if scope == "selection":
        elements = run_tapir("GetSelectedElements").get("elements", [])
        if element_types is None:
            return elements
        details = get_details_of_elements(elements, ["type"])
        return [e for e, d in zip(elements, details) if d.get("type") in element_types]

    filters = list(filters or [])
    if scope == "story":
        filters.append("OnActualFloor")
    parameters = {"filters": filters} if filters else {}
    if element_types is None:
        return _without_sub_element_objects(run_tapir("GetAllElements", parameters).get("elements", []), filters)
    elements = []
    for element_type in element_types:
        try:
            elements += run_tapir("GetElementsByType", {"elementType": element_type, **parameters}).get("elements", [])
        except ArchicadError as e:
            print(f"Skipping {element_type}: {e}")
    return elements


# --- progress in the Tapir Palette (ShowScriptProgress) ------------------------------------------

# False once Archicad answered that its Tapir has no ShowScriptProgress (an older build), so a script asks once.
_progress_available = True


def _show_script_progress(parameters: dict) -> dict | None:
    """ Calls ShowScriptProgress without printing anything: an older Tapir answers that the command does not
    exist, which is no error for a script that only wants to show its progress. """
    global _progress_available
    if not _progress_available:
        return None
    body = {"command": "API.ExecuteAddOnCommand", "parameters": {
        "addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": "ShowScriptProgress"},
        "addOnCommandParameters": parameters}}
    request = urllib.request.Request(f"{aclib.host}:{aclib.port}", json.dumps(body).encode("utf-8"),
                                     {"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(request, timeout=10) as response:
            answer = json.loads(response.read())
    except (urllib.error.URLError, ConnectionError, OSError, ValueError):
        return None
    if not answer.get("succeeded"):
        _progress_available = False
        return None
    return (answer.get("result") or {}).get("addOnCommandResponse")


def show_progress(text: str, done: int = 0, total: int = 0) -> bool:
    """ Shows the script's progress in the Tapir Palette: a ring with done of total as a percentage over the Run
    button (spinning with total 0), the text in place of the script list, and a red Stop button. Returns True once
    the user clicked Stop, so the script can stop at a safe point; False with the palette closed or an older Tapir.
    Call end_progress when the script is done (the palette also clears it when the script ends). """
    response = _show_script_progress({"text": text, "done": max(0, done), "total": max(0, total)})
    return bool(response and response.get("stopRequested"))


def end_progress() -> None:
    """ Gives the Tapir Palette its buttons back after show_progress. """
    _show_script_progress({"end": True})
