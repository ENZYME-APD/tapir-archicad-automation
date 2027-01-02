using GH_IO.Serialization;
using Grasshopper.Kernel.Special;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows.Forms;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ArchiCad;

namespace TapirGrasshopperPlugin.Components.UtilitiesComponents
{
    // A drop-down of the values an input takes: the fixed words of the
    // command's schema, or the stories, favorites, classification systems or
    // attributes of the open project, read from Archicad. A component's
    // "Add options list" menu places it on an input (InputOptions finds what
    // the input takes); placed from the ribbon, its menu says what to list.
    // The list is read from Archicad only when it is made or refreshed, so a
    // definition opens without Archicad and keeps the value chosen.
    public class ArchicadOptionsValueList : ValueList
    {
        private OptionSource _source = OptionSource.Stories;
        private string _attributeType = "Layer";
        private string _elementType;
        private OptionValue _gives = OptionValue.Index;
        private bool _ready;

        public ArchicadOptionsValueList()
            : base(
                "ArchicadOptions",
                "The values an input takes, to pick from: the stories, layers, building materials, " +
                "composites, profiles, surfaces and other attributes, favorites or classification systems " +
                "of the open project, read from Archicad, or the fixed words a command takes. " +
                "Right-click an input's component and choose Add options list to place one on it, or " +
                "right-click this list to choose what it lists and to refresh it from Archicad.",
                GroupNames.Utilities)
        {
            _ready = true;
            ListItems.Clear();
            ListItems.Add(new GH_ValueListItem("Right-click: what to list", "\"\""));
        }

        private string _inputName;

        // Sets the list up for the input's options and fills it.
        public void Configure(
            InputOption option,
            string inputName)
        {
            _inputName = inputName;
            _source = option.Source;
            _attributeType = option.AttributeType ?? _attributeType;
            _elementType = option.ElementType;
            _gives = option.Gives;

            if (option.Source == OptionSource.Fixed)
            {
                ListItems.Clear();
                foreach (var value in option.Values)
                {
                    var expression = Quote(value);
                    if (expression != null)
                    {
                        ListItems.Add(new GH_ValueListItem(value, expression));
                    }
                }
                if (ListItems.Count == 0)
                {
                    ListItems.Add(new GH_ValueListItem("(no options)", "\"\""));
                }
                ListItems[0].Selected = true;
                UpdateName();
                return;
            }

            ReadFromArchicad(false);
        }

        private void UpdateName()
        {
            NickName = Title;
        }

        private string Title
        {
            get
            {
                switch (_source)
                {
                    case OptionSource.Fixed:
                        return string.IsNullOrEmpty(_inputName) ? "Options" : _inputName;
                    case OptionSource.Stories:
                        return "Stories";
                    case OptionSource.Favorites:
                        return string.IsNullOrEmpty(_elementType) ? "Favorites" : _elementType + " Favorites";
                    case OptionSource.ClassificationSystems:
                        return "Classification Systems";
                    default:
                        var choice = AttributeChoices.FirstOrDefault(a => a[0] == _attributeType);
                        return choice != null ? choice[1] : _attributeType;
                }
            }
        }

        public override void RefreshItems()
        {
            ReadFromArchicad(true);
        }

        // keepOnFailure: a refresh that cannot reach Archicad keeps the items
        // it has; a list just made or switched to another kind says why it is
        // empty instead of showing the items of another kind.
        private void ReadFromArchicad(
            bool keepOnFailure)
        {
            // The base constructor calls RefreshItems before this list is set
            // up; the list is read from Archicad only on request.
            if (!_ready || _source == OptionSource.Fixed)
            {
                return;
            }

            var previous = SelectedItems.Count > 0 ? SelectedItems[0].Expression : null;
            List<KeyValuePair<string, string>> items;
            string error;
            if (!TryRead(out items, out error))
            {
                if (!keepOnFailure)
                {
                    ListItems.Clear();
                    ListItems.Add(
                        new GH_ValueListItem("(not read: right-click > Refresh from Archicad)", "\"\"")
                        {
                            Selected = true
                        });
                    UpdateName();
                }
                // Also shown in the list's tooltip; a solution clears it.
                this.AddError("Archicad did not give the list: " + error);
                ExpireSolution(true);
                return;
            }

            ListItems.Clear();
            foreach (var item in items)
            {
                ListItems.Add(
                    new GH_ValueListItem(item.Key, item.Value)
                    {
                        Selected = item.Value == previous
                    });
            }

            if (ListItems.Count == 0)
            {
                ListItems.Add(new GH_ValueListItem("(none in the project)", "\"\""));
            }
            if (SelectedItems.Count == 0)
            {
                ListItems[0].Selected = true;
            }

            UpdateName();
            ExpireSolution(true);
        }

        // name shown -> expression, of the project's items.
        private bool TryRead(
            out List<KeyValuePair<string, string>> items,
            out string error)
        {
            items = new List<KeyValuePair<string, string>>();
            error = null;
            switch (_source)
            {
                case OptionSource.Stories:
                {
                    var response = SendAddOnCommand("GetStories", null);
                    if (!response.Succeeded)
                    {
                        error = response.GetErrorMessage();
                        return false;
                    }
                    foreach (var story in Array(response.Result, "stories"))
                    {
                        var index = story["index"]?.ToString();
                        var name = story["name"]?.ToString() ?? "";
                        Add(items, index + " · " + name, _gives == OptionValue.Name ? Quote(name) : index);
                    }
                    return true;
                }
                case OptionSource.Favorites:
                {
                    var types = string.IsNullOrEmpty(_elementType)
                        ? InputOptions.ElementTypes
                        : new List<string> { _elementType };
                    foreach (var type in types)
                    {
                        var response = SendAddOnCommand(
                            "GetFavoritesByType",
                            new JObject { ["elementType"] = type });
                        if (!response.Succeeded)
                        {
                            // Every type is asked for when none is set; one
                            // Archicad has no favorites of is left out.
                            if (types.Count == 1)
                            {
                                error = response.GetErrorMessage();
                                return false;
                            }
                            continue;
                        }
                        foreach (var name in Array(response.Result, "favorites"))
                        {
                            Add(items, name.ToString(), Quote(name.ToString()));
                        }
                    }
                    return true;
                }
                case OptionSource.ClassificationSystems:
                {
                    var response = SendAddOnCommand("GetAllClassificationSystems", null);
                    if (!response.Succeeded)
                    {
                        error = response.GetErrorMessage();
                        return false;
                    }
                    foreach (var system in Array(response.Result, "classificationSystems"))
                    {
                        var name = system["name"]?.ToString() ?? "";
                        var version = system["version"]?.ToString();
                        var guid = system["classificationSystemId"]?["guid"]?.ToString();
                        Add(items, string.IsNullOrEmpty(version) ? name : name + " " + version,
                            _gives == OptionValue.Name ? Quote(name) : Quote(guid));
                    }
                    return true;
                }
                default:
                {
                    var response = SendAddOnCommand(
                        "GetAttributesByType",
                        new JObject { ["attributeType"] = _attributeType });
                    if (!response.Succeeded)
                    {
                        error = response.GetErrorMessage();
                        return false;
                    }
                    foreach (var attribute in Array(response.Result, "attributes"))
                    {
                        var name = attribute["name"]?.ToString() ?? "";
                        var index = attribute["index"]?.ToObject<double?>();
                        var guid = attribute["attributeId"]?["guid"]?.ToString();
                        string expression;
                        switch (_gives)
                        {
                            case OptionValue.Index:
                                expression = index.HasValue ? ((long) index.Value).ToString() : null;
                                break;
                            case OptionValue.Guid:
                                expression = Quote(guid);
                                break;
                            default:
                                expression = Quote(name);
                                break;
                        }
                        Add(items, name, expression);
                    }
                    return true;
                }
            }
        }

        private CommandResponse SendAddOnCommand(
            string commandName,
            JObject parameters)
        {
            return new ArchicadConnection(ConnectionSettings.Port).SendAddOnCommand(
                "TapirCommand",
                commandName,
                parameters ?? new JObject());
        }

        private static IEnumerable<JToken> Array(
            JObject result,
            string key)
        {
            return result?[key] as JArray ?? new JArray();
        }

        // An item whose value cannot be written as an expression (a name with a
        // double quote) is left out rather than sent changed.
        private static void Add(
            List<KeyValuePair<string, string>> items,
            string name,
            string expression)
        {
            if (!string.IsNullOrEmpty(expression))
            {
                items.Add(new KeyValuePair<string, string>(name, expression));
            }
        }

        private static string Quote(
            string text)
        {
            return text == null || text.Contains("\"") ? null : "\"" + text + "\"";
        }

        // -------------------------------------------------------------- menu --

        private static readonly string[][] AttributeChoices =
        {
            new[] { "Layer", "Layers" },
            new[] { "LayerCombination", "Layer Combinations" },
            new[] { "BuildingMaterial", "Building Materials" },
            new[] { "Composite", "Composites" },
            new[] { "Profile", "Profiles" },
            new[] { "Surface", "Surfaces" },
            new[] { "Fill", "Fills" },
            new[] { "Line", "Line Types" },
            new[] { "ZoneCategory", "Zone Categories" },
            new[] { "PenTable", "Pen Tables" },
            new[] { "MEPSystem", "MEP Systems" },
            new[] { "OperationProfile", "Operation Profiles" }
        };

        public override void AppendAdditionalMenuItems(
            ToolStripDropDown menu)
        {
            base.AppendAdditionalMenuItems(menu);

            if (_source != OptionSource.Fixed)
            {
                Menu_AppendItem(menu, "Refresh from Archicad", (s, e) => RefreshItems());
            }

            var list = Menu_AppendItem(menu, "List");
            AddChoice(list, "Stories", _source == OptionSource.Stories,
                () => Choose(OptionSource.Stories, null, null, OptionValue.Index));
            foreach (var attribute in AttributeChoices)
            {
                var type = attribute[0];
                AddChoice(list, attribute[1],
                    _source == OptionSource.Attributes && _attributeType == type,
                    () => Choose(OptionSource.Attributes, type, null, OptionValue.Name));
            }
            AddChoice(list, "Classification Systems", _source == OptionSource.ClassificationSystems,
                () => Choose(OptionSource.ClassificationSystems, null, null, OptionValue.Guid));

            var favorites = Menu_AppendItem(list.DropDown, "Favorites");
            favorites.Checked = _source == OptionSource.Favorites;
            AddChoice(favorites, "Every element type",
                _source == OptionSource.Favorites && string.IsNullOrEmpty(_elementType),
                () => Choose(OptionSource.Favorites, null, null, OptionValue.Name));
            foreach (var type in InputOptions.ElementTypes)
            {
                var elementType = type;
                AddChoice(favorites, type, _source == OptionSource.Favorites && _elementType == type,
                    () => Choose(OptionSource.Favorites, null, elementType, OptionValue.Name));
            }

            if (_source == OptionSource.Stories ||
                _source == OptionSource.Attributes ||
                _source == OptionSource.ClassificationSystems)
            {
                var gives = Menu_AppendItem(menu, "Gives");
                if (_source != OptionSource.ClassificationSystems)
                {
                    AddChoice(gives, "Index", _gives == OptionValue.Index, () => SetGives(OptionValue.Index));
                }
                AddChoice(gives, "Name", _gives == OptionValue.Name, () => SetGives(OptionValue.Name));
                if (_source != OptionSource.Stories)
                {
                    AddChoice(gives, "Guid", _gives == OptionValue.Guid, () => SetGives(OptionValue.Guid));
                }
            }
        }

        private static void AddChoice(
            ToolStripMenuItem parent,
            string text,
            bool chosen,
            Action choose)
        {
            Menu_AppendItem(parent.DropDown, text, (s, e) => choose(), true, chosen);
        }

        private void Choose(
            OptionSource source,
            string attributeType,
            string elementType,
            OptionValue gives)
        {
            RecordUndoEvent("Options list");
            _source = source;
            _attributeType = attributeType ?? _attributeType;
            _elementType = elementType;
            _gives = gives;
            ReadFromArchicad(false);
        }

        private void SetGives(
            OptionValue gives)
        {
            RecordUndoEvent("Options list gives");
            _gives = gives;
            ReadFromArchicad(false);
        }

        // ------------------------------------------------------- saved file --

        public override bool Write(
            GH_IWriter writer)
        {
            writer.SetInt32("TapirOptionSource", (int) _source);
            writer.SetString("TapirAttributeType", _attributeType ?? "");
            writer.SetString("TapirElementType", _elementType ?? "");
            writer.SetInt32("TapirOptionGives", (int) _gives);
            return base.Write(writer);
        }

        public override bool Read(
            GH_IReader reader)
        {
            if (reader.ItemExists("TapirOptionSource"))
            {
                _source = (OptionSource) reader.GetInt32("TapirOptionSource");
                _attributeType = reader.GetString("TapirAttributeType");
                _elementType = reader.GetString("TapirElementType");
                if (string.IsNullOrEmpty(_elementType))
                {
                    _elementType = null;
                }
                _gives = (OptionValue) reader.GetInt32("TapirOptionGives");
            }
            return base.Read(reader);
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ArchicadOptionsValueList;

        public override Guid ComponentGuid =>
            new Guid("6f1d8e3a-4b2c-4c57-9a0e-2d7b5e91c3f4");
    }
}
