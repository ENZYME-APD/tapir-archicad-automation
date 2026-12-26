# Grasshopper plugin: a ribbon people can use

Status: proposal, for the Grasshopper task force to review (Discord #dev-grasshopper-plugin, 7 Dec 2026).

## The problem

The plugin has about 870 components for 846 add-on commands: nearly one component per command. About
790 of them were added since July 2026, most by the bots' coverage loop (`grasshopper_coverage_issues.yml`),
which opens an issue every week for the commands that have no component yet. Today 329 components are
"Get..." something and 27 ribbon panels hold them. People who use the plugin say they can no longer find
what they need or follow what was added.

Hiding a few components only makes the list shorter. Finding things still works the same way. The fix is
to organise the ribbon around the tasks an architect does, not around the commands.

## The idea

**About 60 components on the ribbon, grouped by task, plus one *Command* component that runs any of the
846 commands.** A person sees a few clear components. To find a rare command, they search in the
*Command* component, not along the ribbon.

| Tab | Components | Replaces today |
|---|---|---|
| **1 Connect** | Archicad (connection, project info) | ~10 |
| **2 Find** | **Elements**: one component with filters (type, story, layer, classification, property value, selection); Stories | ~60 "Get...Elements" variants |
| **3 Element data** | Properties (read and write), Classifications, GDL Parameters, Geometry (as Rhino geometry), Quantities | ~150 Get/Set components |
| **4 Design Tools** | Walls, Slabs, Columns, Beams, Roofs, Doors, Windows, Zones... (the 15 tool components that exist) | ~70 |
| **5 Document Tools** | Lines, Texts, Labels, Fills, Drawings... (the 11 tool components that exist) | ~40 |
| **6 Attributes** | One per attribute type, built like the tool components: Layers, Surfaces, Building Materials, Composites, Profiles... | ~80 |
| **7 Views & Layouts** | Views, Layouts, Drawings, Publish | ~90 Navigator components |
| **8 Project** | Stories, Design Options, Teamwork, Revisions, Issues, IFC | ~150 |
| **Advanced** | **Command**: pick any command from a searchable list, and its inputs and outputs appear by themselves. **Run Together**: several commands as one undo step (today's ExecuteCommands). | everything else |

## How it fits together

- **The same Element goes through every tab.** Find returns elements, Element data reads or changes
  them, and the tool components edit them, so a definition's wires go from left to right.
- **The Command component is the safety net.** A component that leaves the ribbon loses nothing, because
  the Command component still runs its command. Its inputs and outputs come from the command's schema,
  which the plugin carries inside it (generated from `docs/commands/*.json` at build time). The parts
  for this already exist: `Components/SchemaCommand.cs` turns a schema into Grasshopper inputs and
  outputs, and `IGH_VariableParameterComponent` (used by `DynamicMultiListFilterComponent`) lets a
  component change its inputs. The chosen command is saved in the .gh file.
- **Old definitions keep working.** Every old component stays in the plugin, off the ribbon and with its
  GUID, until a planned major release removes it. Right-clicking an old component on the canvas offers
  *Replace with Command component*, set to the same command and wired the same way.
- **The bots stop adding one component per command.** The coverage loop is turned off
  (`GRASSHOPPER_COVERAGE_ISSUES=false`) while this is built. Afterwards, the coverage counts a command
  as covered when the Command component can run it, and a new component on the ribbon needs the task
  force's agreement.

## Build order

1. **Command component.** It comes first because nothing else can leave the ribbon before it exists.
2. **Find > Elements.** Almost every definition starts with it.
3. **Properties and Classifications**, one component each that reads and writes.
4. **Attributes**, one component per attribute type, built like the tool components.
5. **Move the rest off the ribbon, one tab at a time.** The task force checks each tab against the
   inventory (`python tools/gh_inventory.py inventory`): what stays, what merges and what only the
   Command component runs.

Each step is its own pull request. It needs a green build and a try in Rhino before it is merged,
because nobody can run Grasshopper in the bots' CI.

## Already in this pull request

- `tools/gh_inventory.py`: a list of every component (panel, hidden or not, the commands it calls, who
  added it and when), and a report of which old Create/Modify components a tool component fully
  replaces.
- 28 old Create/Modify components that a tool component fully replaces are hidden from the ribbon. Saved
  definitions keep working, and each one names the component that replaces it. This is the first, small
  part of step 5. Three are not hidden yet because the tool component lacks an input: CreateObjects and
  CreateLamps (`databaseId`) and LabelElements (`libraryPartName`).

## Decisions for the task force

- The tabs and the components on each, as in the table above.
- Whether old components get the *Replace with Command component* menu item, or only stay hidden.
- When the hidden components are removed (a major release).
- The rule for the bots from now on: no new ribbon component without the task force's agreement.
