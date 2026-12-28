# /// script
# requires-python = ">=3.9"
# dependencies = []
# ///

# /// tapir
# category = "modeling-geometry"
# archicad-versions = [27, 28, 29, 30]
# min-tapir-version = "1.7.3"
# changes = "model"
# ///

"""
Hatch to 3D

Turns selected floor plan hatches into Morph volumes. The height comes either
from each hatch's numeric Element ID or from a height the user assigns to its
foreground fill pen. The new volumes are grouped per layer and get a chosen
building material.

The script talks to Archicad through the Tapir add-on on the port the palette
passes with --port (default 19723) and uses the Python standard library only.
It is a window-based tool; run it from the Tapir palette.
"""

from __future__ import annotations

import glob
import json
import math
import os
import sys
import traceback
import urllib.error
import urllib.request
from dataclasses import dataclass, field

# --------------------------------------------------------------------------- #
# Configuration
# --------------------------------------------------------------------------- #

DEFAULT_PORT = 19723
# Creating a large batch of Morphs can take a while. Reads of the selection,
# layers and materials are expected to answer quickly.
REQUEST_TIMEOUT = 600.0
READ_TIMEOUT = 30.0

DETAILS_BATCH = 100
CREATE_BATCH = 100

WINDOW_MIN_SIZE = (700, 640)
STATUS_COLORS = {
    "info": "#c99c47",
    "ok": "#1b7f3b",
    "warning": "#a15c00",
    "error": "#c62828",
}

# Project working unit -> (label, metres per unit). Geometry sent to Tapir is
# always in metres, so the height the user types is converted with this.
LENGTH_UNITS = {
    "Meter": ("m", 1.0),
    "Decimeter": ("dm", 0.1),
    "Centimeter": ("cm", 0.01),
    "Millimeter": ("mm", 0.001),
    "FootFracInch": ("ft", 0.3048),
    "FootDecInch": ("ft", 0.3048),
    "DecFoot": ("ft", 0.3048),
    "FracInch": ("in", 0.0254),
    "DecInch": ("in", 0.0254),
}

# Curves become straight morph edges; 15 degrees per segment is smooth enough
# at building scale.
ARC_SEGMENT_ANGLE = math.pi / 12

# First entry of the material list: no buildingMaterialId is sent, so
# CreateMorphs keeps the Morph tool's current material.
MORPH_DEFAULT_MATERIAL = "Morph tool default"


# --------------------------------------------------------------------------- #
# Errors and the Archicad/Tapir connection
# --------------------------------------------------------------------------- #


class ArchicadError(RuntimeError):
    """A fatal problem: no connection, a refused command or a bad project state."""


def format_error(error: object) -> str:
    """Renders an Archicad error ({code, message}) or a plain value as text."""
    if isinstance(error, dict):
        message = str(error.get("message", "Unknown error")).strip()
        code = error.get("code")
        return f"{message} (code {code})" if code is not None else message
    return str(error)


def is_error_item(value: object) -> bool:
    """True for the {"error": {...}} entries Tapir puts into result arrays."""
    return isinstance(value, dict) and "error" in value


def port_from_argv(argv: list[str]) -> int:
    """The --port the Tapir palette passes, or DEFAULT_PORT."""
    for index, argument in enumerate(argv):
        if argument == "--port" and index + 1 < len(argv):
            return int(argv[index + 1])
        if argument.startswith("--port="):
            return int(argument.split("=", 1)[1])
    return DEFAULT_PORT


class TapirClient:
    """Sends Tapir commands to a running Archicad."""

    def __init__(self, port: int = DEFAULT_PORT, timeout: float = REQUEST_TIMEOUT) -> None:
        self.url = f"http://127.0.0.1:{port}"
        self.timeout = timeout

    def _post(self, payload: dict, timeout: float | None = None) -> dict:
        wait = self.timeout if timeout is None else timeout
        body = json.dumps(payload).encode("utf-8")
        request = urllib.request.Request(
            self.url, data=body, headers={"Content-Type": "application/json"}
        )
        try:
            with urllib.request.urlopen(request, timeout=wait) as response:
                raw = response.read()
        except urllib.error.HTTPError as exc:
            detail = exc.read().decode("utf-8", "replace")
            raise ArchicadError(
                f"Archicad answered HTTP {exc.code} on {self.url}: {detail or exc.reason}"
            ) from exc
        except urllib.error.URLError as exc:
            if isinstance(exc.reason, TimeoutError) or "timed out" in str(exc.reason):
                raise ArchicadError(
                    f"Archicad did not answer on {self.url} within "
                    f"{wait:.0f} seconds. The project may be busy; try again."
                ) from exc
            raise ArchicadError(
                f"Cannot reach Archicad on {self.url}: {exc.reason}. "
                "Is Archicad running with an open project and is the Tapir add-on installed?"
            ) from exc
        except OSError as exc:
            raise ArchicadError(f"Cannot reach Archicad on {self.url}: {exc}") from exc
        try:
            return json.loads(raw.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise ArchicadError(f"Archicad sent an answer that is not JSON: {exc}") from exc

    def run(
        self, command: str, parameters: dict | None = None, timeout: float | None = None
    ) -> dict:
        """Runs a Tapir command and returns its response object.

        timeout overrides the client's default for this call.
        """
        answer = self._post(
            {
                "command": "API.ExecuteAddOnCommand",
                "parameters": {
                    "addOnCommandId": {
                        "commandNamespace": "TapirCommand",
                        "commandName": command,
                    },
                    "addOnCommandParameters": parameters or {},
                },
            },
            timeout,
        )
        if not answer.get("succeeded"):
            raise ArchicadError(
                f"Archicad refused '{command}': {format_error(answer.get('error'))}"
            )
        result = answer.get("result") or {}
        response = result.get("addOnCommandResponse")
        if response is None:
            raise ArchicadError(f"'{command}' returned no response.")
        if is_error_item(response):
            raise ArchicadError(f"'{command}' failed: {format_error(response['error'])}")
        return response


def guid_of_element(item: dict) -> str:
    element = item.get("elementId")
    while isinstance(element, dict) and isinstance(element.get("elementId"), dict):
        element = element["elementId"]
    return str(element.get("guid", "")) if isinstance(element, dict) else ""


def element_ref(guid: str) -> dict:
    return {"elementId": {"guid": guid}}


def chunked(items: list, size: int) -> list[list]:
    return [items[start:start + size] for start in range(0, len(items), size)]


# --------------------------------------------------------------------------- #
# Geometry
# --------------------------------------------------------------------------- #


def point_from_coordinate(coordinate: dict) -> tuple[float, float]:
    return (float(coordinate.get("x", 0.0)), float(coordinate.get("y", 0.0)))


def arc_points(
    start: tuple[float, float], end: tuple[float, float], angle: float
) -> list[tuple[float, float]]:
    """Points strictly between start and end on a bulged arc.

    Tapir's arcAngle is positive when the arc lies on the right-hand side of
    the straight segment from its begin to its end point.
    """
    dx, dy = end[0] - start[0], end[1] - start[1]
    distance = math.hypot(dx, dy)
    if distance == 0.0 or angle == 0.0:
        return []
    mid_x, mid_y = (start[0] + end[0]) / 2.0, (start[1] + end[1]) / 2.0
    if abs(abs(angle) - math.pi) < 1e-9:
        center_x, center_y = mid_x, mid_y
    else:
        offset = (distance / 2.0) / math.tan(abs(angle) / 2.0)
        # The arc bulges to one side, so the center is on the other side.
        normal = (-dy / distance, dx / distance) if angle > 0 else (dy / distance, -dx / distance)
        center_x, center_y = mid_x + normal[0] * offset, mid_y + normal[1] * offset
    radius = math.hypot(start[0] - center_x, start[1] - center_y)
    start_angle = math.atan2(start[1] - center_y, start[0] - center_x)
    steps = max(2, int(math.ceil(abs(angle) / ARC_SEGMENT_ANGLE)))
    return [
        (
            center_x + radius * math.cos(start_angle + angle * step / steps),
            center_y + radius * math.sin(start_angle + angle * step / steps),
        )
        for step in range(1, steps)
    ]


def tessellate(
    coordinates: list[dict], arcs: list[dict] | None
) -> list[tuple[float, float]]:
    """A hatch outline as a closed point loop, arcs replaced by short chords."""
    points = [point_from_coordinate(coordinate) for coordinate in coordinates]
    if len(points) < 3:
        return []
    closed = points[0] == points[-1]
    segment_count = len(points) - 1 if closed else len(points)
    arc_angles: dict[tuple[int, int], float] = {}
    for arc in arcs or []:
        try:
            key = (int(arc["begIndex"]), int(arc["endIndex"]))
        except (KeyError, TypeError, ValueError):
            continue
        arc_angles[key] = float(arc.get("arcAngle", 0.0))

    result: list[tuple[float, float]] = []
    for index in range(segment_count):
        following = (index + 1) % len(points)
        start, end = points[index], points[following]
        result.append(start)
        angle = arc_angles.get((index, following))
        if angle is None:
            reverse = arc_angles.get((following, index))
            angle = -reverse if reverse is not None else 0.0
        result.extend(arc_points(start, end, angle))

    deduped: list[tuple[float, float]] = []
    for point in result:
        if not deduped or deduped[-1] != point:
            deduped.append(point)
    if len(deduped) > 1 and deduped[0] == deduped[-1]:
        deduped.pop()
    return deduped if len(deduped) >= 3 else []


def signed_area(points: list[tuple[float, float]]) -> float:
    area = 0.0
    for index, (x, y) in enumerate(points):
        next_x, next_y = points[(index + 1) % len(points)]
        area += x * next_y - next_x * y
    return area / 2.0


def oriented(points: list[tuple[float, float]], clockwise: bool) -> list[tuple[float, float]]:
    is_clockwise = signed_area(points) < 0.0
    return list(reversed(points)) if is_clockwise != clockwise else list(points)


def morph_body(
    outline: list[tuple[float, float]],
    holes: list[list[tuple[float, float]]],
    height: float,
) -> dict:
    """A closed prism from a floor plan polygon, local to the morph base point.

    Morph faces are counterclockwise seen from outside; the bottom face is
    therefore reversed and its holes follow it.
    """
    if len(outline) < 3:
        raise ValueError("the hatch outline has fewer than three points")
    outer = oriented(outline, clockwise=False)
    hole_loops = [
        loop for loop in (oriented(hole, clockwise=True) for hole in holes) if len(loop) >= 3
    ]

    vertices: list[dict] = []

    def add(points: list[tuple[float, float]], z: float) -> list[int]:
        indices = []
        for x, y in points:
            vertices.append({"x": x, "y": y, "z": z})
            indices.append(len(vertices) - 1)
        return indices

    bottom = add(outer, 0.0)
    top = add(outer, height)
    bottom_holes = [add(hole, 0.0) for hole in hole_loops]
    top_holes = [add(hole, height) for hole in hole_loops]

    polygons = [
        {
            "vertexIds": top,
            "holes": [{"vertexIds": hole} for hole in top_holes],
        },
        {
            "vertexIds": list(reversed(bottom)),
            "holes": [{"vertexIds": list(reversed(hole))} for hole in bottom_holes],
        },
    ]

    def add_sides(bottom_ids: list[int], top_ids: list[int]) -> None:
        for index in range(len(bottom_ids)):
            following = (index + 1) % len(bottom_ids)
            polygons.append(
                {
                    "vertexIds": [
                        bottom_ids[index],
                        bottom_ids[following],
                        top_ids[following],
                        top_ids[index],
                    ]
                }
            )

    add_sides(bottom, top)
    for hole_bottom, hole_top in zip(bottom_holes, top_holes):
        add_sides(hole_bottom, hole_top)

    return {"bodyType": "Solid", "vertices": vertices, "polygons": polygons}


def color_hex(color: dict) -> str:
    """A Tapir RGB colour (0.0-1.0 channels) as #rrggbb; "" when unreadable."""
    try:
        channels = [
            max(0, min(255, int(round(float(color[key]) * 255))))
            for key in ("red", "green", "blue")
        ]
    except (KeyError, TypeError, ValueError):
        return ""
    return "#%02x%02x%02x" % tuple(channels)


def parse_height(text: str) -> float | None:
    """A positive number, accepting a decimal comma; None when invalid."""
    cleaned = text.strip().replace(" ", "")
    if not cleaned:
        return None
    if "," in cleaned and "." not in cleaned:
        cleaned = cleaned.replace(",", ".")
    try:
        value = float(cleaned)
    except ValueError:
        return None
    if not math.isfinite(value) or value <= 0.0:
        return None
    return value


# --------------------------------------------------------------------------- #
# Reading the selection
# --------------------------------------------------------------------------- #


@dataclass
class HatchInfo:
    guid: str
    id_text: str
    fill_pen: int | None
    layer_index: int
    floor_index: int
    outline: list[tuple[float, float]]
    holes: list[list[tuple[float, float]]] = field(default_factory=list)


@dataclass
class LayerInfo:
    index: int
    name: str
    attribute_id: str = ""
    locked: bool = False
    hidden: bool = False

    def editable(self) -> bool:
        return not self.locked and not self.hidden

    def display_name(self) -> str:
        """The layer's name for the window; a nameless layer keeps its number.

        Archicad's built-in default layer can come back as a bare control
        character, which would otherwise be an invisible, blank row.
        """
        printable = "".join(character for character in self.name if character.isprintable())
        return printable.strip() or f"Layer {self.index}"


class HatchScene:
    """Reads the selected hatches, the project's layers and building materials."""

    def __init__(self, client: TapirClient) -> None:
        self.client = client
        self.hatches: list[HatchInfo] = []
        self.other_elements = 0
        self.layers: dict[int, LayerInfo] = {}
        self.default_layer_guid = ""
        self.materials: list[tuple[str, dict]] = []
        self.pen_colors: dict[int, str] = {}
        self.unit_label = "m"
        self.unit_factor = 1.0
        self.notes: list[str] = []

    # -- reading ----------------------------------------------------------- #

    def _run(self, command: str, parameters: dict | None = None) -> dict:
        """A read-only command; it must not wait the create timeout."""
        return self.client.run(command, parameters, timeout=READ_TIMEOUT)

    def load(self) -> None:
        self.hatches = []
        self.other_elements = 0
        self.notes = []
        self.default_layer_guid = ""
        try:
            self._read_selection()
        finally:
            # Layers, materials and the unit do not depend on the selection;
            # they are read even when it could not be read (e.g. nothing
            # selected), so the dropdowns are filled on the first open.
            for step in (
                self._read_pens,
                self._read_default_layer,
                self._read_layers,
                self._read_materials,
                self._read_unit,
            ):
                try:
                    step()
                except ArchicadError:
                    pass

    def _read_selection(self) -> None:
        window = self._run("GetCurrentWindowType")
        if window.get("currentWindowType") != "FloorPlan":
            raise ArchicadError(
                "Open the floor plan before running Hatch to 3D. Hatches are "
                "processed in the view they were selected in, and Morphs are "
                "created on the floor plan."
            )

        selection = self._run("GetSelectedElements").get("elements", [])
        selection = [item for item in selection if not is_error_item(item)]
        if not selection:
            raise ArchicadError("Nothing is selected. Select one or more hatches in the floor plan.")

        # Read the type first: a mixed selection can hold thousands of walls and
        # slabs whose full details would be computed for nothing.
        types: list[dict] = []
        for batch in chunked(selection, DETAILS_BATCH):
            types.extend(
                self._run(
                    "GetDetailsOfElements", {"elements": batch, "fields": ["type"]}
                ).get("detailsOfElements", [])
            )

        hatch_refs: list[dict] = []
        for element, item in zip(selection, types):
            if is_error_item(item):
                self.notes.append(
                    f"one selected element could not be read: {format_error(item['error'])}"
                )
            elif item.get("type") == "Hatch":
                hatch_refs.append(element)
            else:
                self.other_elements += 1

        details: list[dict] = []
        for batch in chunked(hatch_refs, DETAILS_BATCH):
            response = self._run(
                "GetDetailsOfElements",
                {
                    "elements": batch,
                    "fields": ["elementId", "type", "id", "floorIndex", "layerIndex", "details"],
                },
            )
            details.extend(response.get("detailsOfElements", []))

        for item in details:
            if is_error_item(item):
                self.notes.append(
                    f"one selected element could not be read: {format_error(item['error'])}"
                )
                continue
            if item.get("type") != "Hatch":
                self.other_elements += 1
                continue
            hatch = self._hatch_from_details(item)
            if hatch is None:
                self.notes.append(f"hatch {item.get('id') or '?'} has no readable outline")
                continue
            self.hatches.append(hatch)

    def _hatch_from_details(self, item: dict) -> HatchInfo | None:
        details = item.get("details") or {}
        coordinates = details.get("coordinates") or []
        holes = []
        for hole in details.get("holes") or []:
            outline = tessellate(
                hole.get("polygonOutline") or hole.get("polygonCoordinates") or [],
                hole.get("polygonArcs") or [],
            )
            if outline:
                holes.append(outline)
        outline = tessellate(coordinates, details.get("arcs") or [])
        if not outline:
            return None
        fill_pen = details.get("fillPenIndex")
        # Tapir reports foregroundColor only when an RGB colour overrides the pen,
        # so the stored pen is not what the user sees in that case.
        if details.get("foregroundColor"):
            fill_pen = None
        return HatchInfo(
            guid=guid_of_element(item),
            id_text=str(item.get("id") or ""),
            fill_pen=int(fill_pen) if isinstance(fill_pen, (int, float)) else None,
            layer_index=int(item.get("layerIndex") or 1),
            floor_index=int(item.get("floorIndex") or 0),
            outline=outline,
            holes=holes,
        )

    def _read_pens(self) -> None:
        self.pen_colors = {}
        pens = self.used_pens()
        if not pens:
            return
        try:
            response = self._run("GetPens", {"indices": pens})
        except ArchicadError:
            self.notes.append(
                "The pen colours could not be read; Tapir 1.8.0 or newer is needed."
            )
            return
        for pen in response.get("pens", []):
            if is_error_item(pen):
                continue
            color = color_hex(pen.get("color") or {})
            if color:
                self.pen_colors[int(pen.get("index") or 0)] = color

    def _read_default_layer(self) -> None:
        """The layer the Morph tool puts new elements on, if Tapir can say."""
        response = self._run(
            "GetLayerOfElementDefaults", {"elementTypes": ["Morph"]}
        )
        for item in response.get("layersOfElementDefaults", []):
            if is_error_item(item):
                continue
            guid = (item.get("layerId") or {}).get("guid")
            if guid:
                self.default_layer_guid = str(guid)
                return

    def _read_layers(self) -> None:
        headers = self._run(
            "GetAttributesByType", {"attributeType": "Layer"}
        ).get("attributes", [])
        headers = [header for header in headers if not is_error_item(header)]
        ids = [{"attributeId": header["attributeId"]} for header in headers]
        self.layers = {}
        for batch in chunked(ids, 200):
            response = self._run("GetLayers", {"attributeIds": batch})
            for layer in response.get("layers", []):
                if is_error_item(layer):
                    continue
                index = int(layer.get("index") or 0)
                self.layers[index] = LayerInfo(
                    index=index,
                    name=str(layer.get("name") or f"Layer {index}"),
                    attribute_id=str((layer.get("attributeId") or {}).get("guid") or ""),
                    locked=bool(layer.get("isLocked")),
                    hidden=bool(layer.get("isHidden")),
                )
        if not self.layers:
            self.notes.append("the project's layers could not be read")

    def _read_materials(self) -> None:
        headers = self._run(
            "GetAttributesByType", {"attributeType": "BuildingMaterial"}
        ).get("attributes", [])
        self.materials = [
            (str(header.get("name") or f"Material {header.get('index')}"), header["attributeId"])
            for header in headers
            if not is_error_item(header) and header.get("attributeId")
        ]
        self.materials.sort(key=lambda item: item[0].casefold())
        if not self.materials:
            self.notes.append("the project has no readable building material")

    def _read_unit(self) -> None:
        try:
            response = self._run(
                "GetProjectPreferences", {"preferenceTypes": ["WorkingUnits"]}
            )
            unit = ((response.get("workingUnits") or {}).get("length") or {}).get("unit")
        except ArchicadError:
            unit = None
        label, factor = LENGTH_UNITS.get(unit, ("m", 1.0))
        self.unit_label, self.unit_factor = label, factor
        if unit is None:
            self.notes.append(
                "The project's working unit could not be read; heights are treated "
                "as metres."
            )

    # -- lookup ------------------------------------------------------------ #

    def layer(self, index: int) -> LayerInfo:
        return self.layers.get(index) or LayerInfo(index, f"Layer {index}")

    def used_pens(self) -> list[int]:
        return sorted({hatch.fill_pen for hatch in self.hatches if hatch.fill_pen is not None})

    def invalid_id_texts(self) -> list[str]:
        """Element IDs that cannot serve as a height in ID mode."""
        return [
            hatch.id_text or "(empty)"
            for hatch in self.hatches
            if parse_height(hatch.id_text) is None
        ]

    def default_layer_index(self) -> int | None:
        """The layer to preselect: Morph tool default, layer 1, first editable."""
        morph_default = next(
            (
                layer
                for layer in self.layers.values()
                if layer.attribute_id
                and layer.attribute_id.casefold() == self.default_layer_guid.casefold()
            ),
            None,
        )
        for candidate in (morph_default, self.layers.get(1)):
            if candidate is not None and candidate.editable():
                return candidate.index
        first_editable = next(
            (
                layer.index
                for layer in sorted(
                    self.layers.values(), key=lambda item: item.display_name().casefold()
                )
                if layer.editable()
            ),
            None,
        )
        if first_editable is not None:
            return first_editable
        if morph_default is not None:
            return morph_default.index
        return 1 if 1 in self.layers else None




# --------------------------------------------------------------------------- #
# Creating the morphs
# --------------------------------------------------------------------------- #


@dataclass
class RunResult:
    created: int = 0
    groups: int = 0
    skipped: list[str] = field(default_factory=list)
    failed: list[str] = field(default_factory=list)


class HatchBuilder:
    """Creates the Morphs and groups them by the layer they landed on."""

    def __init__(self, client: TapirClient, scene: HatchScene) -> None:
        self.client = client
        self.scene = scene

    def run(
        self,
        source: str,
        pen_heights: dict[int, float],
        target_layer: int | None,
        material_id: dict | None,
    ) -> RunResult:
        result = RunResult()
        morphs: list[dict] = []
        morph_layers: list[int] = []
        invalid_ids: list[str] = []

        for hatch in self.scene.hatches:
            if source == "id":
                height = parse_height(hatch.id_text)
                if height is None:
                    invalid_ids.append(hatch.id_text or "(empty)")
                    continue
            else:
                if hatch.fill_pen is None:
                    result.skipped.append(
                        f"hatch {hatch.id_text or hatch.guid[:8]} has no foreground fill pen"
                    )
                    continue
                height = pen_heights.get(hatch.fill_pen)
                if height is None:
                    continue

            height_m = height * self.scene.unit_factor
            layer_index = target_layer if target_layer is not None else hatch.layer_index
            layer = self.scene.layer(layer_index)
            if not layer.editable():
                state = "locked" if layer.locked else "hidden"
                result.skipped.append(
                    f"hatch {hatch.id_text or hatch.guid[:8]}: layer {layer.name!r} is {state}"
                )
                continue
            try:
                body = morph_body(hatch.outline, hatch.holes, height_m)
            except ValueError as exc:
                result.skipped.append(
                    f"hatch {hatch.id_text or hatch.guid[:8]}: {exc}"
                )
                continue
            morph = {
                "basePoint": {"x": 0.0, "y": 0.0, "z": 0.0},
                "level": 0.0,
                "floorIndex": hatch.floor_index,
                "layerIndex": layer_index,
                "body": body,
            }
            # No material id: CreateMorphs uses the Morph tool's current one.
            if material_id is not None:
                morph["buildingMaterialId"] = material_id
            morphs.append(morph)
            morph_layers.append(layer_index)

        if invalid_ids:
            examples = ", ".join(repr(value) for value in invalid_ids[:5])
            more = " ..." if len(invalid_ids) > 5 else ""
            result.skipped.append(
                f"{len(invalid_ids)} hatch(es) skipped: the Element ID is not a positive "
                f"number in {self.scene.unit_label} ({examples}{more})"
            )

        created_by_layer: dict[int, list[dict]] = {}
        for start in range(0, len(morphs), CREATE_BATCH):
            batch = morphs[start:start + CREATE_BATCH]
            batch_layers = morph_layers[start:start + CREATE_BATCH]
            try:
                response = self.client.run("CreateMorphs", {"morphsData": batch})
            except ArchicadError as exc:
                # Earlier batches are already in the project; report them instead
                # of letting the error hide the partial result.
                message = f"creating morphs {start + 1}-{start + len(batch)}: {exc}"
                if start + len(batch) < len(morphs):
                    message += "; later morphs were not attempted"
                result.failed.append(message)
                break
            elements = response.get("elements", [])
            for index, element in enumerate(elements):
                if index >= len(batch):
                    break
                if is_error_item(element):
                    result.failed.append(format_error(element["error"]))
                    continue
                guid = guid_of_element(element)
                if not guid:
                    result.failed.append("Archicad returned no element for a new morph")
                    continue
                result.created += 1
                created_by_layer.setdefault(batch_layers[index], []).append(element_ref(guid))
            if len(elements) < len(batch):
                result.failed.append(
                    f"{len(batch) - len(elements)} morph(s) got no answer from Archicad"
                )

        result.groups = self._group_by_layer(created_by_layer, result)
        return result

    def _group_by_layer(
        self, created_by_layer: dict[int, list[dict]], result: RunResult
    ) -> int:
        groups = 0
        for layer_index, elements in sorted(created_by_layer.items()):
            if len(elements) < 2:
                continue
            try:
                response = self.client.run(
                    "CreateGroups", {"elementGroups": [{"elements": elements}]}
                )
            except ArchicadError as exc:
                result.failed.append(
                    f"grouping on layer {self.scene.layer(layer_index).name!r}: {exc}"
                )
                continue
            group_ids = response.get("groupGuids", [])
            if group_ids and not is_error_item(group_ids[0]):
                groups += 1
            else:
                detail = format_error(group_ids[0]["error"]) if group_ids else "no answer"
                result.failed.append(
                    f"grouping on layer {self.scene.layer(layer_index).name!r}: {detail}"
                )
        return groups


# --------------------------------------------------------------------------- #
# Window
# --------------------------------------------------------------------------- #


def load_tkinter():
    """Returns tkinter's modules, or None when this Python was built without it."""
    _prepare_tk()
    try:
        import tkinter as tk
        from tkinter import font as tkfont, ttk
    except ImportError:
        return None
    return tk, ttk, tkfont


def _prepare_tk() -> None:
    """Windows scaling and Tcl/Tk paths, as in Tapir's own script windows."""
    if sys.platform == "win32":
        try:
            import ctypes

            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except (AttributeError, OSError):
            pass
        return
    for variable, pattern, marker in (
        ("TCL_LIBRARY", "tcl8.*", "init.tcl"),
        ("TK_LIBRARY", "tk8.*", "tk.tcl"),
    ):
        if os.environ.get(variable):
            continue
        found = sorted(glob.glob(os.path.join(sys.base_prefix, "lib", pattern, marker)))
        if found:
            os.environ[variable] = os.path.dirname(found[-1])


class HatchTo3DWindow:
    """One window: what to build, where to put it and with which material."""

    def __init__(self, scene: HatchScene, builder: HatchBuilder) -> None:
        tk_modules = load_tkinter()
        if tk_modules is None:
            raise RuntimeError(
                "Hatch to 3D needs a Python with tkinter. The python.org installer "
                "and Homebrew's python-tk include it."
            )
        tk, ttk, tkfont = tk_modules
        self.tk = tk
        self.ttk = ttk
        self.scene = scene
        self.builder = builder

        self.pen_vars: dict[int, object] = {}
        self.pen_widgets: list[tuple[object, object]] = []
        self.layer_choices: dict[str, int] = {}
        self.material_ids: list[dict | None] = []

        self.root = tk.Tk()
        self.root.title("Hatch to 3D")
        self.root.minsize(*WINDOW_MIN_SIZE)
        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(2, weight=1)

        style = ttk.Style(self.root)
        family = tkfont.nametofont("TkDefaultFont").actual("family")
        style.configure("Title.TLabel", font=(family, 15, "bold"))
        style.configure("Muted.TLabel", foreground=STATUS_COLORS["info"])
        style.configure("Warning.TLabel", foreground=STATUS_COLORS["error"])

        header = ttk.Frame(self.root, padding=(16, 14, 16, 8))
        header.grid(row=0, column=0, sticky="ew")
        header.columnconfigure(0, weight=1)
        ttk.Label(header, text="Hatch to 3D", style="Title.TLabel").grid(
            row=0, column=0, sticky="w"
        )
        ttk.Label(
            header,
            text="Turns the selected floor plan hatches into Morph volumes.",
            style="Muted.TLabel",
        ).grid(row=1, column=0, sticky="w", pady=(3, 0))

        ttk.Separator(self.root).grid(row=1, column=0, sticky="ew")

        self.body = ttk.Frame(self.root, padding=(16, 12))
        self.body.grid(row=2, column=0, sticky="nsew")
        self.body.columnconfigure(0, weight=1)
        self._build_body()

        ttk.Separator(self.root).grid(row=3, column=0, sticky="ew")

        footer = ttk.Frame(self.root, padding=(16, 8))
        footer.grid(row=4, column=0, sticky="ew")
        footer.columnconfigure(0, weight=1)
        self.status = ttk.Label(
            footer, text="", foreground=STATUS_COLORS["info"], justify="left", wraplength=640
        )
        self.status.grid(row=0, column=0, sticky="w", padx=(0, 10))
        self.keep_on_top = self.tk.BooleanVar(value=True)
        self.ttk.Checkbutton(
            footer, text="Keep on top", variable=self.keep_on_top, command=self._apply_topmost
        ).grid(row=1, column=0, sticky="w", pady=(6, 0))
        self.run_button = ttk.Button(footer, text="Run", command=self._guarded(self.run))
        self.run_button.grid(row=0, column=3, rowspan=2, sticky="e")
        ttk.Button(footer, text="Close", command=self.close).grid(
            row=0, column=2, rowspan=2, sticky="e", padx=(0, 6)
        )
        ttk.Button(
            footer, text="Reload selection", command=self._guarded(self._load_selection)
        ).grid(row=0, column=1, rowspan=2, sticky="e", padx=(0, 6))

        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.bind("<Escape>", lambda _event: self.close())

        self.source.trace_add("write", lambda *_args: self._sync_source())
        self._load_selection()
        self._apply_topmost()

    # -- layout ------------------------------------------------------------ #

    def _build_body(self) -> None:
        self.selection_label = self.ttk.Label(
            self.body, text="", style="Muted.TLabel", justify="left", wraplength=640
        )
        self.selection_label.grid(row=0, column=0, sticky="ew")

        height_box = self.ttk.LabelFrame(self.body, text="Height", padding=(10, 8))
        height_box.grid(row=1, column=0, sticky="ew", pady=(10, 0))
        height_box.columnconfigure(0, weight=1)

        self.source = self.tk.StringVar(value="pen")
        self.ttk.Radiobutton(
            height_box,
            text="By hatch Element ID (the ID must be a positive number)",
            value="id",
            variable=self.source,
        ).grid(row=0, column=0, sticky="w")
        self.id_warning = self.ttk.Label(
            height_box, text="", style="Warning.TLabel", justify="left", wraplength=260
        )
        self.id_warning.grid(row=0, column=1, sticky="w", padx=(10, 0))
        self.ttk.Radiobutton(
            height_box,
            text="By foreground fill pen (set a height for each pen used)",
            value="pen",
            variable=self.source,
        ).grid(row=1, column=0, sticky="w", pady=(2, 0))

        self.pen_frame = self.ttk.Frame(height_box)
        self.pen_frame.grid(row=2, column=0, columnspan=2, sticky="ew", pady=(6, 0))
        self.pen_frame.columnconfigure(0, weight=1)
        self.pen_canvas = self.tk.Canvas(
            self.pen_frame, height=110, highlightthickness=0, borderwidth=0,
            background=self.root.cget("background"),
        )
        scrollbar = self.ttk.Scrollbar(
            self.pen_frame, orient="vertical", command=self.pen_canvas.yview
        )
        self.pen_canvas.configure(yscrollcommand=scrollbar.set)
        self.pen_canvas.grid(row=0, column=0, sticky="ew")
        scrollbar.grid(row=0, column=1, sticky="ns")
        self.pen_inner = self.ttk.Frame(self.pen_canvas)
        self.pen_window = self.pen_canvas.create_window(
            (0, 0), window=self.pen_inner, anchor="nw"
        )
        self.pen_inner.bind(
            "<Configure>",
            lambda _event: self.pen_canvas.configure(scrollregion=self.pen_canvas.bbox("all")),
        )
        self.pen_canvas.bind(
            "<Configure>",
            lambda event: self.pen_canvas.itemconfigure(self.pen_window, width=event.width),
        )

        layer_box = self.ttk.LabelFrame(self.body, text="Layer", padding=(10, 8))
        layer_box.grid(row=2, column=0, sticky="ew", pady=(10, 0))
        layer_box.columnconfigure(1, weight=1)
        self.layer_mode = self.tk.StringVar(value="hatch")
        self.ttk.Radiobutton(
            layer_box,
            text="Same layer as each hatch",
            value="hatch",
            variable=self.layer_mode,
        ).grid(row=0, column=0, columnspan=2, sticky="w")
        self.ttk.Radiobutton(
            layer_box,
            text="Existing layer:",
            value="chosen",
            variable=self.layer_mode,
        ).grid(row=1, column=0, sticky="w", pady=(2, 0))
        self.layer_choice = self.ttk.Combobox(layer_box, state="readonly", values=[])
        self.layer_choice.grid(row=1, column=1, sticky="ew", padx=(6, 0), pady=(2, 0))

        material_box = self.ttk.LabelFrame(self.body, text="Material", padding=(10, 8))
        material_box.grid(row=3, column=0, sticky="ew", pady=(10, 0))
        material_box.columnconfigure(0, weight=1)
        self.material_choice = self.ttk.Combobox(material_box, state="readonly", values=[])
        self.material_choice.grid(row=0, column=0, sticky="ew")

        self.hint = self.ttk.Label(
            self.body, text="", style="Muted.TLabel", justify="left", wraplength=640
        )
        self.hint.grid(row=4, column=0, sticky="ew", pady=(8, 0))

    # -- reading ----------------------------------------------------------- #

    def _load_selection(self) -> None:
        self.set_status("Reading the selection...")
        self.root.update_idletasks()
        try:
            self.scene.load()
        except ArchicadError as exc:
            self._fill_pens()
            self._fill_layers()
            self._fill_materials()
            self.hint.configure(text="")
            self.id_warning.configure(text="")
            self.run_button.state(["disabled"])
            self.selection_label.configure(text="The selection could not be read.")
            self.set_status(str(exc), "error")
            return

        hatch_count = len(self.scene.hatches)
        parts = [f"{hatch_count} hatch(es) selected"]
        if self.scene.other_elements:
            parts.append(f"{self.scene.other_elements} other selected element(s) ignored")
        self.selection_label.configure(text=", ".join(parts) + ".")
        self._fill_pens()
        self._fill_layers()
        self._fill_materials()
        self._sync_source()
        self._update_id_warning()
        if not hatch_count:
            self.run_button.state(["disabled"])
            self.set_status(
                "The selection contains no hatch. Select hatches in the floor plan and "
                "press Reload selection.",
                "warning",
            )
            return
        self.run_button.state(["!disabled"])
        self.hint.configure(
            text="Morphs use the Morph tool's current settings; only their layer and "
            "material are set here unless the material stays on \"Morph tool default\"."
        )
        notes = " ".join(self.scene.notes)
        self.set_status(
            f"Ready. Heights are entered in {self.scene.unit_label}. " + notes,
            "warning" if notes else "info",
        )

    def _fill_pens(self) -> None:
        for child in self.pen_inner.winfo_children():
            child.destroy()
        self.pen_vars = {}
        self.pen_widgets = []
        pens = self.scene.used_pens()
        if not pens:
            self.ttk.Label(
                self.pen_inner,
                text="No foreground fill pen found in the selection.",
                style="Muted.TLabel",
            ).grid(row=0, column=0, sticky="w")
            return
        self.pen_inner.columnconfigure(4, weight=1)
        for row, pen in enumerate(pens):
            swatch = self.tk.Canvas(
                self.pen_inner,
                width=14,
                height=14,
                borderwidth=0,
                highlightthickness=1,
                highlightbackground="#7f7f7f",
                background=self.scene.pen_colors.get(pen, "#ffffff"),
            )
            swatch.grid(row=row, column=0, sticky="w", pady=2)
            number = self.ttk.Label(self.pen_inner, text=str(pen), width=4)
            number.grid(row=row, column=1, sticky="w", padx=(4, 0), pady=1)
            variable = self.tk.StringVar()
            entry = self.ttk.Entry(self.pen_inner, textvariable=variable, width=10)
            entry.grid(row=row, column=2, sticky="w", padx=(8, 6), pady=1)
            self.ttk.Label(self.pen_inner, text=self.scene.unit_label).grid(
                row=row, column=3, sticky="w", pady=1
            )
            self.pen_vars[pen] = variable
            self.pen_widgets.append((entry, number))

    def _sync_source(self) -> None:
        """The pen heights only matter in pen mode; lock them in ID mode."""
        enabled = self.source.get() == "pen"
        for entry, number in self.pen_widgets:
            entry.configure(state="normal" if enabled else "disabled")
            number.configure(foreground="" if enabled else "#9a9a9a")

    def _update_id_warning(self) -> None:
        invalid = self.scene.invalid_id_texts()
        if invalid:
            self.id_warning.configure(
                text=f"{len(invalid)} Element ID(s) are not a positive number."
            )
        else:
            self.id_warning.configure(text="")

    def _fill_layers(self) -> None:
        self.layer_choices = {}
        values = []
        for layer in sorted(
            self.scene.layers.values(), key=lambda item: item.display_name().casefold()
        ):
            # Same order as Archicad's own layer popup: alphabetical by name.
            label = layer.display_name()
            if label in self.layer_choices:
                label = f"{label} · {layer.index}"
            marks = []
            if layer.locked:
                marks.append("locked")
            if layer.hidden:
                marks.append("hidden")
            if marks:
                label += " (" + ", ".join(marks) + ")"
            self.layer_choices[label] = layer.index
            values.append(label)
        self.layer_choice.configure(values=values)
        if values:
            default_index = self.scene.default_layer_index()
            position = next(
                (
                    position
                    for position, value in enumerate(values)
                    if self.layer_choices[value] == default_index
                ),
                0,
            )
            self.layer_choice.current(position)

    def _fill_materials(self) -> None:
        # First entry: let CreateMorphs use the Morph tool's current material.
        self.material_ids = [None]
        values = [MORPH_DEFAULT_MATERIAL]
        for name, attribute_id in self.scene.materials:
            values.append(name)
            self.material_ids.append(attribute_id)
        self.material_choice.configure(values=values)
        self.material_choice.current(0)

    # -- state ------------------------------------------------------------- #

    def set_status(self, text: str, kind: str = "info") -> None:
        self.status.configure(
            text=text, foreground=STATUS_COLORS.get(kind, STATUS_COLORS["info"])
        )
        self.root.update_idletasks()

    def _apply_topmost(self) -> None:
        self.root.attributes("-topmost", bool(self.keep_on_top.get()))

    def _set_busy(self, busy: bool) -> None:
        self.run_button.state(["disabled"] if busy else ["!disabled"])
        self.root.configure(cursor="watch" if busy else "")
        self.root.update()

    def _guarded(self, action):
        """Shows an unexpected failure in the status line instead of killing the window."""

        def run():
            try:
                action()
            except ArchicadError as exc:
                self._set_busy(False)
                self.set_status(str(exc), "error")
            except Exception as exc:  # noqa: BLE001 - the window must stay usable
                self._set_busy(False)
                traceback.print_exc()
                self.set_status(f"Unexpected error: {type(exc).__name__}: {exc}", "error")

        return run

    # -- run --------------------------------------------------------------- #

    def run(self) -> None:
        if not self.scene.hatches:
            name = self.selection_label.cget("text")
            self.set_status("There is nothing to convert. " + name, "warning")
            return

        source = self.source.get()
        pen_heights: dict[int, float] = {}
        if source == "pen":
            missing = []
            for pen, variable in self.pen_vars.items():
                value = parse_height(variable.get())
                if value is None:
                    missing.append(pen)
                else:
                    pen_heights[pen] = value
            if missing:
                pens = ", ".join(str(pen) for pen in missing)
                self.set_status(
                    f"Enter a positive height in {self.scene.unit_label} for pen(s) {pens}.",
                    "error",
                )
                return
            if not self.pen_vars:
                self.set_status(
                    "No hatch in the selection has a foreground fill pen. Use the "
                    "Element ID option instead.",
                    "error",
                )
                return

        target_layer = None
        if self.layer_mode.get() == "chosen":
            chosen = self.layer_choice.get()
            target_layer = self.layer_choices.get(chosen)
            if target_layer is None:
                self.set_status("Choose the existing layer for the new volumes.", "error")
                return
            layer = self.scene.layer(target_layer)
            if not layer.editable():
                state = "locked" if layer.locked else "hidden"
                self.set_status(
                    f"The chosen layer {layer.name!r} is {state}. Choose another layer.",
                    "error",
                )
                return

        material_index = self.material_choice.current()
        if material_index < 0 or material_index >= len(self.material_ids):
            self.set_status("Choose a material for the new volumes.", "error")
            return
        material_id = self.material_ids[material_index]

        self._set_busy(True)
        self.set_status("Creating Morph volumes...")
        try:
            result = self.builder.run(source, pen_heights, target_layer, material_id)
        finally:
            self._set_busy(False)

        parts = [f"Created {result.created} Morph volume(s)"]
        if result.groups:
            parts.append(f"in {result.groups} group(s)")
        message = " ".join(parts) + "."
        if result.skipped:
            message += " Skipped " + "; ".join(result.skipped[:3])
            if len(result.skipped) > 3:
                message += f" (+{len(result.skipped) - 3} more)"
            message += "."
        if result.failed:
            message += " Failed: " + " / ".join(result.failed[:3])
            if len(result.failed) > 3:
                message += f" (+{len(result.failed) - 3} more)"
        if result.created:
            self.set_status(message, "warning" if (result.failed or result.skipped) else "ok")
        else:
            self.set_status(message or "Nothing was created.", "error")

    # -- lifecycle --------------------------------------------------------- #

    def close(self) -> None:
        self.root.destroy()

    def run_window(self) -> None:
        self.root.mainloop()


# --------------------------------------------------------------------------- #
# Start
# --------------------------------------------------------------------------- #


def main() -> int:
    argv = sys.argv[1:]
    if "--self-check" in argv:
        assert parse_height("1.5") == 1.5
        assert parse_height("2,5") == 2.5
        assert parse_height("0") is None
        assert parse_height("x") is None
        assert parse_height("") is None
        assert color_hex({"red": 1.0, "green": 0.5, "blue": 0.0}) == "#ff8000"
        assert color_hex({}) == ""
        assert LayerInfo(1, "\x14").display_name() == "Layer 1"
        assert LayerInfo(2, " Walls ").display_name() == "Walls"
        scene = HatchScene(None)  # type: ignore[arg-type] - only layer lookups
        scene.layers = {
            1: LayerInfo(1, "\x14"),
            2: LayerInfo(2, "B Wall", "guid-2"),
            3: LayerInfo(3, "A Wall"),
        }
        scene.default_layer_guid = "guid-2"
        assert scene.default_layer_index() == 2
        scene.default_layer_guid = ""
        assert scene.default_layer_index() == 1
        scene.layers[1].locked = True
        assert scene.default_layer_index() == 3
        hatch_item = {
            "elementId": {"guid": "rgb"},
            "details": {
                "coordinates": [
                    {"x": 0.0, "y": 0.0},
                    {"x": 1.0, "y": 0.0},
                    {"x": 0.0, "y": 1.0},
                ],
                "fillPenIndex": 2,
            },
        }
        plain_hatch = scene._hatch_from_details(hatch_item)
        assert plain_hatch is not None and plain_hatch.fill_pen == 2
        hatch_item["details"]["foregroundColor"] = {"red": 1.0, "green": 0.0, "blue": 0.0}
        rgb_hatch = scene._hatch_from_details(hatch_item)
        assert rgb_hatch is not None and rgb_hatch.fill_pen is None
        square = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
        assert signed_area(square) > 0
        assert signed_area(oriented(square, clockwise=True)) < 0
        # A quarter circle bulging below the chord (positive arc on the right).
        arc = arc_points((0.0, 0.0), (1.0, 0.0), math.pi / 2)
        assert all(y < 0 for _x, y in arc), arc
        body = morph_body(square, [[(0.25, 0.25), (0.25, 0.75), (0.75, 0.75), (0.75, 0.25)]], 3.0)
        assert len(body["vertices"]) == 16
        assert len(body["polygons"]) == 10  # top, bottom, 4 outer sides, 4 hole sides
        assert port_from_argv(["--port", "12345"]) == 12345
        return 0
    try:
        port = port_from_argv(argv)
    except ValueError:
        print("The --port argument is not a number.", file=sys.stderr)
        return 1
    client = TapirClient(port=port)
    scene = HatchScene(client)
    builder = HatchBuilder(client, scene)
    try:
        window = HatchTo3DWindow(scene, builder)
    except Exception as exc:  # noqa: BLE001 - report the reason instead of a traceback
        print(f"The window could not be opened: {exc}", file=sys.stderr)
        return 1
    window.run_window()
    return 0


if __name__ == "__main__":
    sys.exit(main())
