# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "element-data-properties"
# archicad-versions = [25, 26, 27, 28, 29, 30]
# min-tapir-version = "2.0.1"
# changes = "model"
# ///

"""Pen Mapping: Replace a pen index across GDL elements, construction elements, 2D drafting elements, and Building Materials & Composites."""

import argparse
import ctypes
import json
import sys
import tkinter as tk
from tkinter import messagebox, ttk
import urllib.error
import urllib.request


class _Obj:
    def __init__(self, data):
        self._raw = data
        for k, v in data.items():
            setattr(self, k, _wrap(v))

    def __getitem__(self, key):
        return self._raw[key]

    def get(self, key, default=None):
        return self._raw.get(key, default)


def _wrap(val):
    if isinstance(val, dict):
        return _Obj(val)
    if isinstance(val, list):
        return [_wrap(x) for x in val]
    return val


def _unwrap(val):
    if hasattr(val, "_raw"):
        return {k: _unwrap(v) for k, v in val._raw.items()}
    if isinstance(val, dict):
        return {k: _unwrap(v) for k, v in val.items()}
    if isinstance(val, list):
        return [_unwrap(x) for x in val]
    return val


class _HttpAddOnCommandId:
    def __init__(self, command_namespace, command_name):
        self.commandNamespace = command_namespace
        self.commandName = command_name


class _HttpACTypes:
    AddOnCommandId = _HttpAddOnCommandId


class _HttpACCommands:
    def __init__(self, port):
        self._url = f"http://127.0.0.1:{port}"

    def _post(self, command, parameters=None):
        payload = {"command": command, "parameters": parameters or {}}
        req = urllib.request.Request(
            self._url,
            data=json.dumps(payload).encode("utf-8"),
            headers={"Content-Type": "application/json; charset=utf-8"},
            method="POST",
        )
        with urllib.request.urlopen(req, timeout=60) as resp:
            return json.loads(resp.read().decode("utf-8"))

    def ExecuteAddOnCommand(self, cmd_id, params):
        body = self._post(
            "API.ExecuteAddOnCommand",
            {
                "addOnCommandId": {
                    "commandNamespace": cmd_id.commandNamespace,
                    "commandName": cmd_id.commandName,
                },
                "addOnCommandParameters": params,
            },
        )
        if not body.get("succeeded"):
            return {"error": body.get("error", body)}
        return body.get("result", {}).get("addOnCommandResponse", {})

    def GetSelectedElements(self):
        body = self._post("API.GetSelectedElements", {})
        return _wrap(body.get("result", {}).get("elements", []))

    def GetElementsByType(self, element_type):
        body = self._post("API.GetElementsByType", {"elementType": element_type})
        return _wrap(body.get("result", {}).get("elements", []))

    def GetAttributesByType(self, attribute_type):
        body = self._post("API.GetAttributesByType", {"attributeType": attribute_type})
        return _wrap(body.get("result", {}).get("attributeIds", []))

    def GetBuildingMaterialAttributes(self, attribute_ids):
        body = self._post(
            "API.GetBuildingMaterialAttributes",
            {"attributeIds": [{"attributeId": _unwrap(a)} for a in attribute_ids]},
        )
        return _wrap(body.get("result", {}).get("attributes", []))

    def GetCompositeAttributes(self, attribute_ids):
        body = self._post(
            "API.GetCompositeAttributes",
            {"attributeIds": [{"attributeId": _unwrap(a)} for a in attribute_ids]},
        )
        return _wrap(body.get("result", {}).get("attributes", []))


def _palette_port():
    """The port of the Archicad the Tapir palette started this script from (--port), or None."""
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument("--port", type=int, default=None)
    args, _unknown = parser.parse_known_args()
    return args.port


def _is_alive(port):
    try:
        req = urllib.request.Request(
            f"http://127.0.0.1:{port}",
            data=b'{"command":"API.IsAlive","parameters":{}}',
            headers={"Content-Type": "application/json"},
            method="POST",
        )
        with urllib.request.urlopen(req, timeout=1.0) as resp:
            body = json.loads(resp.read().decode("utf-8"))
        return bool(body.get("succeeded"))
    except (urllib.error.URLError, OSError, ValueError):
        return False


class ACConnection:
    def __init__(self, port):
        self.port = port
        self.commands = _HttpACCommands(port)
        self.types = _HttpACTypes()

    @classmethod
    def connect(cls):
        # Started from the Tapir palette: talk to that Archicad only, also when several are open.
        port = _palette_port()
        if port is not None:
            return cls(port) if _is_alive(port) else None
        # Run by hand: the first Archicad found on this computer.
        for port in range(19723, 19745):
            if _is_alive(port):
                return cls(port)
        return None


GDL_ELEMENT_TYPES = ["Object", "Window", "Door", "Lamp", "Skylight", "Label"]
CONSTR_ELEMENT_TYPES = ["Wall", "Slab", "Roof", "Column", "Beam", "Mesh", "Morph", "Shell", "Zone"]
DRAFT_ELEMENT_TYPES = ["Line", "PolyLine", "Hatch", "Text", "Label", "Dimension", "LevelDimension"]

# Mapping from Archicad element type -> Tapir Modify* command and payload array key
MODIFY_MAP = {
    "Wall": ("ModifyWalls", "wallsWithDetails"),
    "Slab": ("ModifySlabs", "slabsWithDetails"),
    "Roof": ("ModifyRoofs", "roofsWithDetails"),
    "Column": ("ModifyColumns", "columnsWithDetails"),
    "Beam": ("ModifyBeams", "beamsWithDetails"),
    "Mesh": ("ModifyMeshes", "meshesData"),
    "Morph": ("ModifyMorphs", "morphsWithDetails"),
    "Shell": ("ModifyShells", "shellsWithDetails"),
    "Zone": ("ModifyZones", "zonesWithDetails"),
    "PolyLine": ("ModifyPolylines", "polylinesWithDetails"),
    "Hatch": ("ModifyHatches", "hatchesWithDetails"),
    "Text": ("ModifyTexts", "textsWithDetails"),
    "Label": ("ModifyLabels", "labelsWithDetails"),
    "Dimension": ("ModifyAssociativeDimensions", "dimensionsWithDetails"),
    "LevelDimension": ("ModifyLevelDimensions", "levelDimensionsWithDetails"),
}

BATCH_SIZE = 200

# Nested objects of GetDetailsOfElements whose pens are written back as a partial object.
NESTED_PEN_KEYS = ("floorFill", "coverFill", "contourLine", "stampPen", "fill")

# Further nested objects per element type: a Text's and a text Label's pens are in "style", a symbol
# Label's in "symbolStyle", the leader line's and arrow's in "leaderLine".
TYPE_NESTED_PEN_KEYS = {
    "Text": ("style",),
    "Label": ("style", "symbolStyle", "leaderLine"),
}

# Top-level pen fields GetDetailsOfElements reports that the Modify command does not take
# (a Text's "pen" is a copy of style.penIndex, which is written instead).
READ_ONLY_PEN_KEYS = {
    "Text": ("pen",),
}

# The Modify commands that take the changed fields in an object of their own, not next to elementId.
MODIFY_DATA_KEY = {
    "Mesh": "meshData",
}


def _to_plain(obj):
    if hasattr(obj, "_raw"):
        return {k: _to_plain(v) for k, v in obj._raw.items()}
    if isinstance(obj, dict):
        return {k: _to_plain(v) for k, v in obj.items()}
    if isinstance(obj, list):
        return [_to_plain(x) for x in obj]
    return obj


def _item_failed(result):
    """True when an item of executionResults or attributeIds reports an error or no success."""
    return not isinstance(result, dict) or result.get("success") is False or "error" in result


def _error_text(result):
    error = result.get("error") if isinstance(result, dict) else None
    if isinstance(error, dict):
        return str(error.get("message") or error)
    return str(error or result)


def _is_pen_key(key):
    kl = str(key).lower()
    if "weight" in kl or "opent" in kl or ("open" in kl and "pen" not in kl):
        return False
    return "pen" in kl


def replace_pen_in_value(val, old_pen, new_pen):
    """Replaces the pen index in single integer values as well as nested GDL arrays."""
    if isinstance(val, int) and not isinstance(val, bool):
        if val == old_pen:
            return new_pen, 1
        return val, 0
    if isinstance(val, list):
        changed = 0
        new_list = []
        for item in val:
            new_item, c = replace_pen_in_value(item, old_pen, new_pen)
            new_list.append(new_item)
            changed += c
        return new_list, changed
    return val, 0


def find_detail_pen_changes(details, old_pen, new_pen, nested_keys=NESTED_PEN_KEYS, read_only_keys=()):
    """Recursively finds pen fields in a GetDetailsOfElements dict and returns (patch_dict, count)."""
    patch = {}
    changed_count = 0
    if not isinstance(details, dict):
        return patch, 0

    for key, val in details.items():
        if key in read_only_keys:
            continue
        if isinstance(val, dict):
            # OverriddenPen: {"overridden": true, "penIndex": 10}
            if "overridden" in val and "penIndex" in val and _is_pen_key(key):
                if val.get("overridden") is True and val.get("penIndex") == old_pen:
                    patch[key] = {"overridden": True, "penIndex": new_pen}
                    changed_count += 1
                continue

            # Nested dicts such as floorFill, coverFill, contourLine, stampPen, fill (and a Text's style)
            if key in nested_keys:
                sub_patch, sub_cnt = find_detail_pen_changes(val, old_pen, new_pen)
                if sub_cnt > 0:
                    if key == "coverFill":
                        # Column/Beam coverFill expects the complete object
                        full_obj = dict(val)
                        full_obj.update(sub_patch)
                        patch[key] = full_obj
                    else:
                        patch[key] = sub_patch
                    changed_count += sub_cnt
                continue

        elif _is_pen_key(key) and isinstance(val, int) and not isinstance(val, bool):
            if val == old_pen:
                patch[key] = new_pen
                changed_count += 1

    return patch, changed_count


def _collect_elements_by_types(acc, target_types, selected_elems=None):
    """Returns a list of element GUID strings, optionally restricted to the current selection."""
    if selected_elems is not None:
        return [str(e.elementId.guid) for e in selected_elems]
    result = []
    seen = set()
    for etype in target_types:
        try:
            for e in acc.GetElementsByType(etype):
                g = str(e.elementId.guid)
                if g not in seen:
                    seen.add(g)
                    result.append(g)
        except Exception:
            pass
    return result


def run_gdl_pen_mapping(acc, act, old_pen, new_pen, selected_elems, log_fn=None):
    guids = _collect_elements_by_types(acc, GDL_ELEMENT_TYPES, selected_elems)
    if not guids:
        return 0, 0, []

    get_cmd = act.AddOnCommandId("TapirCommand", "GetGDLParametersOfElements")
    set_cmd = act.AddOnCommandId("TapirCommand", "SetGDLParametersOfElements")

    updated_elements = 0
    updated_params = 0
    errors = []

    for i in range(0, len(guids), BATCH_SIZE):
        if log_fn:
            log_fn(f"GDL elements {i + 1}–{min(i + BATCH_SIZE, len(guids))} of {len(guids)}...")
        batch = guids[i : i + BATCH_SIZE]
        res = acc.ExecuteAddOnCommand(
            get_cmd,
            {"elements": [{"elementId": {"guid": g}} for g in batch]},
        )
        gdl_list = res.get("gdlParametersOfElements", []) if isinstance(res, dict) else []

        to_set = []
        counts = []
        for g, gdl_data in zip(batch, gdl_list):
            if not isinstance(gdl_data, dict):
                continue
            changed_params = []
            element_count = 0
            for p in gdl_data.get("parameters", []):
                p_type = str(p.get("type", "")).lower()
                if "pen" not in p_type:
                    continue
                new_val, count = replace_pen_in_value(p.get("value"), old_pen, new_pen)
                if count > 0:
                    changed_params.append({"name": p["name"], "value": new_val})
                    element_count += count
            if changed_params:
                to_set.append({"elementId": {"guid": g}, "gdlParameters": changed_params})
                counts.append(element_count)

        if to_set:
            res = acc.ExecuteAddOnCommand(set_cmd, {"elementsWithGDLParameters": to_set})
            if isinstance(res, dict) and "error" in res:
                errors.append(f"GDL elements: {_error_text(res)}")
                continue
            exec_res = res.get("executionResults", []) if isinstance(res, dict) else []
            # Count only the elements Archicad reports as changed.
            for count, r in zip(counts, exec_res):
                if _item_failed(r):
                    errors.append(f"GDL element: {_error_text(r)}")
                else:
                    updated_elements += 1
                    updated_params += count

    return updated_elements, updated_params, errors


def run_details_pen_mapping(acc, act, target_types, old_pen, new_pen, selected_elems, label, log_fn=None):
    """Replaces pen indices in construction or 2D drafting elements via GetDetailsOfElements + Modify*."""
    guids = _collect_elements_by_types(acc, target_types, selected_elems)
    if not guids:
        return 0, 0, []

    get_det_cmd = act.AddOnCommandId("TapirCommand", "GetDetailsOfElements")
    allowed_set = set(target_types)
    updates_by_type = {}

    for i in range(0, len(guids), BATCH_SIZE):
        if log_fn:
            log_fn(f"{label} {i + 1}–{min(i + BATCH_SIZE, len(guids))} of {len(guids)}...")
        batch = guids[i : i + BATCH_SIZE]
        res = acc.ExecuteAddOnCommand(
            get_det_cmd,
            {"elements": [{"elementId": {"guid": g}} for g in batch]},
        )
        det_list = res.get("detailsOfElements", []) if isinstance(res, dict) else []

        for g, det_item in zip(batch, det_list):
            if not isinstance(det_item, dict):
                continue
            etype = str(det_item.get("type", ""))
            if etype not in allowed_set:
                continue
            patch, cnt = find_detail_pen_changes(
                det_item.get("details", {}),
                old_pen,
                new_pen,
                NESTED_PEN_KEYS + TYPE_NESTED_PEN_KEYS.get(etype, ()),
                READ_ONLY_PEN_KEYS.get(etype, ()),
            )
            if cnt > 0:
                payload_item = {"elementId": {"guid": g}}
                if etype in MODIFY_DATA_KEY:
                    payload_item[MODIFY_DATA_KEY[etype]] = patch
                else:
                    payload_item.update(patch)
                updates_by_type.setdefault(etype, []).append((payload_item, cnt))

    updated_elements = 0
    updated_params = 0
    errors = []

    for etype, entries in updates_by_type.items():
        if etype not in MODIFY_MAP:
            # No Tapir command changes the pen of this element type (Lines): say so instead of skipping silently.
            errors.append(
                f"{etype}: {len(entries)} element(s) use pen {old_pen}, but Tapir has no command that changes "
                f"their pen, so they were left as they are."
            )
            continue
        cmd_name, array_key = MODIFY_MAP[etype]
        mod_cmd = act.AddOnCommandId("TapirCommand", cmd_name)
        for i in range(0, len(entries), 100):
            batch = entries[i : i + 100]
            try:
                res = acc.ExecuteAddOnCommand(mod_cmd, {array_key: [item for item, _cnt in batch]})
                if isinstance(res, dict) and "error" in res:
                    errors.append(f"{etype}: {_error_text(res)}")
                    continue
                exec_res = res.get("executionResults", []) if isinstance(res, dict) else []
                # Count only the elements Archicad reports as changed.
                for (_item, cnt), r in zip(batch, exec_res):
                    if _item_failed(r):
                        errors.append(f"{etype}: {_error_text(r)}")
                    else:
                        updated_elements += 1
                        updated_params += cnt
            except Exception as exc:
                errors.append(f"{etype}: {exc}")

    return updated_elements, updated_params, errors


def _count_created(res, label, errors):
    """Counts the attributes a Create* command with overwriteExisting reports as written."""
    if isinstance(res, dict) and "error" in res:
        errors.append(f"{label}: {_error_text(res)}")
        return 0
    items = res.get("attributeIds", []) if isinstance(res, dict) else []
    done = 0
    for r in items:
        if isinstance(r, dict) and "error" in r:
            errors.append(f"{label}: {_error_text(r)}")
        else:
            done += 1
    return done


def run_attribute_pen_mapping(acc, act, old_pen, new_pen, log_fn=None):
    """Replaces pen indices in Building Materials (cutFillPen / background) and Composites (the frame pen of each skin; the skin separator lines keep their pens)."""
    bm_changed = 0
    comp_changed = 0
    errors = []

    # 1. Building Materials
    try:
        if log_fn:
            log_fn("Checking Building Materials (attributes)...")
        bm_attrs = acc.GetAttributesByType("BuildingMaterial")
        if bm_attrs:
            bm_details = acc.GetBuildingMaterialAttributes([a.attributeId for a in bm_attrs])
            bm_updates = []
            for item in bm_details:
                bm = _to_plain(item).get("buildingMaterialAttribute")
                if not isinstance(bm, dict):
                    continue
                upd = {"attributeId": bm["attributeId"], "name": bm["name"]}
                hit = False
                if bm.get("cutFillPenIndex") == old_pen:
                    upd["cutFillPen"] = new_pen
                    hit = True
                if bm.get("cutFillBackgroundPenIndex") == old_pen:
                    upd["cutFillBackgroundPen"] = new_pen
                    hit = True
                if hit:
                    bm_updates.append(upd)

            if bm_updates:
                res = acc.ExecuteAddOnCommand(
                    act.AddOnCommandId("TapirCommand", "CreateBuildingMaterials"),
                    {"buildingMaterialDataArray": bm_updates, "overwriteExisting": True},
                )
                bm_changed = _count_created(res, "Building Materials", errors)
    except Exception as exc:
        errors.append(f"Building Materials: {exc}")

    # 2. Composites
    try:
        if log_fn:
            log_fn("Checking Composites (attributes)...")
        comp_attrs = acc.GetAttributesByType("Composite")
        if comp_attrs:
            comp_details = acc.GetCompositeAttributes([a.attributeId for a in comp_attrs])
            comp_updates = []
            for item in comp_details:
                comp = _to_plain(item).get("compositeAttribute")
                if not isinstance(comp, dict):
                    continue
                skins_in = comp.get("compositeSkins", [])
                skins_out = []
                hit = False
                for s_wrap in skins_in:
                    s = s_wrap.get("compositeSkin", s_wrap) if isinstance(s_wrap, dict) else {}
                    if not isinstance(s, dict):
                        continue
                    if s.get("isCore"):
                        s_type = "Core"
                    elif s.get("isFinish"):
                        s_type = "Finish"
                    else:
                        s_type = "Other"
                    f_pen = int(s.get("framePenIndex", 1))
                    if f_pen == old_pen:
                        f_pen = new_pen
                        hit = True
                    bm_id = s.get("buildingMaterialId", {})
                    if isinstance(bm_id, dict) and "attributeId" in bm_id:
                        bm_id = {"attributeId": bm_id["attributeId"]}
                    skins_out.append(
                        {
                            "type": s_type,
                            "buildingMaterialId": bm_id,
                            "framePen": f_pen,
                            "thickness": float(s.get("thickness", 0.0)),
                        }
                    )
                if hit and skins_out:
                    comp_updates.append(
                        {
                            "attributeId": comp["attributeId"],
                            "name": comp["name"],
                            "skins": skins_out,
                        }
                    )

            if comp_updates:
                res = acc.ExecuteAddOnCommand(
                    act.AddOnCommandId("TapirCommand", "CreateComposites"),
                    {"compositeDataArray": comp_updates, "overwriteExisting": True},
                )
                comp_changed = _count_created(res, "Composites", errors)
    except Exception as exc:
        errors.append(f"Composites: {exc}")

    return bm_changed, comp_changed, errors


def center_on_archicad(root, acc=None, act=None):
    """Centers the Tkinter dialog on the active Archicad main window (Windows) or screen (fallback)."""
    root.update_idletasks()
    win_w = root.winfo_reqwidth()
    win_h = root.winfo_reqheight()

    target_rect = None
    if sys.platform == "win32":
        try:
            from ctypes import wintypes

            user32 = ctypes.windll.user32
            WNDENUMPROC = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
            proj_name = ""
            if acc is not None and act is not None:
                try:
                    info = acc.ExecuteAddOnCommand(act.AddOnCommandId("TapirCommand", "GetProjectInfo"), {})
                    if isinstance(info, dict):
                        proj_name = str(info.get("projectName") or "").strip().lower()
                except Exception:
                    pass

            frames = []

            def _cb(hwnd, _lparam):
                if not user32.IsWindowVisible(hwnd):
                    return True
                cls = ctypes.create_unicode_buffer(256)
                user32.GetClassNameW(hwnd, cls, 256)
                if cls.value == "DGFrameWindow":
                    title_buf = ctypes.create_unicode_buffer(512)
                    user32.GetWindowTextW(hwnd, title_buf, 512)
                    frames.append((hwnd, title_buf.value.lower()))
                return True

            user32.EnumWindows(WNDENUMPROC(_cb), 0)

            chosen = None
            if proj_name:
                for hwnd, title in frames:
                    if proj_name in title:
                        chosen = hwnd
                        break
            if chosen is None and frames:
                fg = user32.GetForegroundWindow()
                for hwnd, _title in frames:
                    if hwnd == fg:
                        chosen = hwnd
                        break
                if chosen is None:
                    chosen = frames[0][0]

            if chosen is not None:
                rect = wintypes.RECT()
                if user32.GetWindowRect(chosen, ctypes.byref(rect)):
                    target_rect = (rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top)
        except Exception:
            target_rect = None

    if target_rect:
        rx, ry, rw, rh = target_rect
        x = rx + (rw - win_w) // 2
        y = ry + (rh - win_h) // 2
    else:
        x = (root.winfo_screenwidth() - win_w) // 2
        y = (root.winfo_screenheight() - win_h) // 2

    root.geometry(f"+{x}+{y}")


def main():
    conn = ACConnection.connect()
    if not conn:
        root = tk.Tk()
        root.withdraw()
        root.attributes("-topmost", True)
        messagebox.showerror("Archicad / Tapir", "Could not connect to a running Archicad instance.", parent=root)
        root.destroy()
        return

    acc = conn.commands
    act = conn.types
    selected_elems = acc.GetSelectedElements()
    selected_count = len(selected_elems)

    root = tk.Tk()
    root.withdraw()
    root.title("Pen Mapping")
    root.resizable(False, False)
    root.attributes("-topmost", True)

    outer = ttk.Frame(root, padding=16)
    outer.pack(fill="both", expand=True)

    map_frame = ttk.LabelFrame(outer, text=" Pen Mapping ", padding=10)
    map_frame.pack(fill="x", pady=(0, 10))
    map_frame.columnconfigure(1, weight=1)

    ttk.Label(map_frame, text="Old Pen Index:").grid(row=0, column=0, sticky="w", padx=(0, 10), pady=3)
    entry_old = ttk.Entry(map_frame, width=14)
    entry_old.grid(row=0, column=1, sticky="w", pady=3)

    ttk.Label(map_frame, text="New Pen Index:").grid(row=1, column=0, sticky="w", padx=(0, 10), pady=3)
    entry_new = ttk.Entry(map_frame, width=14)
    entry_new.grid(row=1, column=1, sticky="w", pady=3)

    scope_frame = ttk.LabelFrame(outer, text=" Scope ", padding=10)
    scope_frame.pack(fill="x", pady=(0, 10))

    var_gdl = tk.BooleanVar(value=True)
    var_constr = tk.BooleanVar(value=False)
    var_draft = tk.BooleanVar(value=False)
    var_attrs = tk.BooleanVar(value=False)
    scope_var = tk.BooleanVar(value=(selected_count > 0))

    ttk.Checkbutton(
        scope_frame,
        text="GDL elements (Objects, Windows, Doors, Lamps, Skylights, Labels)",
        variable=var_gdl,
    ).pack(anchor="w", pady=(0, 3))

    ttk.Checkbutton(
        scope_frame,
        text="Construction elements (Walls, Slabs, Roofs, Columns, Beams, Zones, ...)",
        variable=var_constr,
    ).pack(anchor="w", pady=(0, 3))

    ttk.Checkbutton(
        scope_frame,
        text="2D elements (Lines, Polylines, Fills, Texts, Labels, Dimensions)",
        variable=var_draft,
    ).pack(anchor="w", pady=(0, 3))

    ttk.Checkbutton(
        scope_frame,
        text="Building Materials & Composites (global attributes)",
        variable=var_attrs,
    ).pack(anchor="w", pady=(0, 6))

    cb_scope = ttk.Checkbutton(
        scope_frame,
        text=f"Selected elements only ({selected_count} selected) – does not apply to attributes",
        variable=scope_var,
    )
    cb_scope.pack(anchor="w")
    if selected_count == 0:
        cb_scope.config(state="disabled")

    var_status = tk.StringVar(value="Ready.")
    ttk.Label(outer, textvariable=var_status, foreground="#1a5fb4").pack(anchor="w", pady=(0, 10))

    btn_row = ttk.Frame(outer)
    btn_row.pack(fill="x")

    def set_status(msg):
        var_status.set(msg)
        root.update_idletasks()

    def on_submit(event=None):
        try:
            old_pen = int(entry_old.get().strip())
            new_pen = int(entry_new.get().strip())
            if not (0 <= old_pen <= 255 and 0 <= new_pen <= 255):
                raise ValueError
        except ValueError:
            messagebox.showwarning(
                "Invalid Input",
                "Please enter valid pen indices between 0 and 255.",
                parent=root,
            )
            return

        if not (var_gdl.get() or var_constr.get() or var_draft.get() or var_attrs.get()):
            messagebox.showwarning(
                "Notice",
                "Please select at least one scope option.",
                parent=root,
            )
            return

        # Say what is about to change before changing anything.
        where = "the selected elements" if scope_var.get() else "the whole project"
        scopes = []
        if var_gdl.get():
            scopes.append(f"• GDL elements ({where})")
        if var_constr.get():
            scopes.append(f"• Construction elements ({where})")
        if var_draft.get():
            scopes.append(f"• 2D elements ({where})")
        if var_attrs.get():
            scopes.append("• Building Materials and Composites (globally, in every element that uses them)")
        ok = messagebox.askyesno(
            "Replace Pen",
            f"Pen {old_pen} → {new_pen} will be replaced in:\n\n" + "\n".join(scopes) + "\n\nContinue?",
            parent=root,
        )
        if not ok:
            return

        btn_run.config(state="disabled")
        btn_cancel.config(state="disabled")
        sel_filter = selected_elems if scope_var.get() else None
        summary = []
        all_errors = []
        total_changed = 0

        try:
            if var_gdl.get():
                ue, up, errs = run_gdl_pen_mapping(acc, act, old_pen, new_pen, sel_filter, log_fn=set_status)
                summary.append(f"• GDL elements: {ue} elements ({up} parameters)")
                all_errors.extend(errs)
                total_changed += ue

            if var_constr.get():
                ue, up, errs = run_details_pen_mapping(
                    acc, act, CONSTR_ELEMENT_TYPES, old_pen, new_pen, sel_filter, "Construction elements", log_fn=set_status
                )
                summary.append(f"• Construction elements: {ue} elements ({up} pen fields)")
                all_errors.extend(errs)
                total_changed += ue

            if var_draft.get():
                ue, up, errs = run_details_pen_mapping(
                    acc, act, DRAFT_ELEMENT_TYPES, old_pen, new_pen, sel_filter, "2D elements", log_fn=set_status
                )
                summary.append(f"• 2D elements: {ue} elements ({up} pen fields)")
                all_errors.extend(errs)
                total_changed += ue

            if var_attrs.get():
                bm_c, comp_c, errs = run_attribute_pen_mapping(acc, act, old_pen, new_pen, log_fn=set_status)
                summary.append(f"• Building Materials: {bm_c} | Composites: {comp_c}")
                all_errors.extend(errs)
                total_changed += bm_c + comp_c

            if total_changed == 0 and not all_errors:
                set_status("Nothing to change.")
                messagebox.showinfo(
                    "Pen Mapping",
                    f"Nothing in the chosen scope uses pen {old_pen}. Nothing was changed.",
                    parent=root,
                )
                root.destroy()
                return

            set_status("Completed with notes." if all_errors else "Completed successfully.")
            msg = f"Pen {old_pen} → {new_pen}\n\n" + "\n".join(summary)
            if all_errors:
                msg += f"\n\nNotes ({len(all_errors)}):\n" + "\n".join(all_errors[:10])
                if len(all_errors) > 10:
                    msg += f"\n... and {len(all_errors) - 10} more."
            messagebox.showinfo("Pen Mapping Completed", msg, parent=root)
            root.destroy()
        except Exception as e:
            set_status("An error occurred.")
            btn_run.config(state="normal")
            btn_cancel.config(state="normal")
            messagebox.showerror("Pen Mapping Error", str(e), parent=root)

    btn_run = ttk.Button(btn_row, text="Replace", command=on_submit)
    btn_run.pack(side="right", padx=(8, 0))
    btn_cancel = ttk.Button(btn_row, text="Cancel", command=root.destroy)
    btn_cancel.pack(side="right")

    root.bind("<Return>", on_submit)
    root.bind("<Escape>", lambda e: root.destroy())

    center_on_archicad(root, acc, act)
    root.deiconify()
    entry_old.focus_set()

    root.mainloop()


if __name__ == "__main__":
    main()
