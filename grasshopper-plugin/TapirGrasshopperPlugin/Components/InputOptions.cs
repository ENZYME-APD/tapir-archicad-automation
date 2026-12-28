using Grasshopper.Kernel;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text.RegularExpressions;

namespace TapirGrasshopperPlugin.Components
{
    // Where the options of an input come from.
    public enum OptionSource
    {
        Fixed,                 // the words of the command's schema (InputOptions.json)
        Stories,               // GetStories
        Attributes,            // GetAttributesByType of AttributeType
        Favorites,             // GetFavoritesByType of ElementType
        ClassificationSystems  // GetAllClassificationSystems
    }

    // What an option of a project list gives the input.
    public enum OptionValue
    {
        Name,
        Index,
        Guid
    }

    // The options an input takes: fixed words, or a list read from the open project.
    public class InputOption
    {
        public OptionSource Source;
        public IReadOnlyList<string> Values;  // Fixed
        public string AttributeType;          // Attributes: Layer, BuildingMaterial, ...
        public string ElementType;            // Favorites; null for every element type
        public OptionValue Gives;
    }

    // Finds the options of a component's input, so its menu can offer a
    // drop-down instead of making the user type the value:
    // - an input of the component's command with fixed words (an enum in the
    //   command's schema), from Resources/InputOptions.json, which
    //   tools/generate_gh_input_options.py writes;
    // - an input that names a project item by its name (LayerIndex,
    //   FloorIndex, BuildingMaterialGuids, FavoriteName, ...): its list is read
    //   from Archicad.
    public static class InputOptions
    {
        private static JObject _table;

        private static JObject Table
        {
            get
            {
                if (_table == null)
                {
                    _table = Load();
                }
                return _table;
            }
        }

        private static JObject Load()
        {
            var assembly = typeof(InputOptions).Assembly;
            using (var stream = assembly.GetManifestResourceStream("InputOptions.json"))
            {
                if (stream == null)
                {
                    return new JObject();
                }
                using (var reader = new StreamReader(stream))
                {
                    return JObject.Parse(reader.ReadToEnd());
                }
            }
        }

        // The name of an input or a key, lower case, singular, Guid as Id. The
        // same rules as normalize in tools/generate_gh_input_options.py.
        public static string Normalize(
            string name)
        {
            var n = Regex.Replace((name ?? "").ToLowerInvariant(), "[^a-z0-9]", "");
            if (n.EndsWith("indices"))
            {
                return n.Substring(0, n.Length - 7) + "index";
            }
            if (n.EndsWith("indexes"))
            {
                return n.Substring(0, n.Length - 2);
            }
            if (n.EndsWith("guids"))
            {
                return n.Substring(0, n.Length - 5) + "id";
            }
            if (n.EndsWith("guid"))
            {
                return n.Substring(0, n.Length - 4) + "id";
            }
            if (n.EndsWith("ies"))
            {
                return n.Substring(0, n.Length - 3) + "y";
            }
            if (n.EndsWith("s") && !n.EndsWith("ss"))
            {
                return n.Substring(0, n.Length - 1);
            }
            return n;
        }

        public static IReadOnlyList<string> ElementTypes
        {
            get
            {
                return Table["lists"]?["ElementType"] is JArray types
                    ? types.Select(t => t.ToString()).ToList()
                    : new List<string>();
            }
        }

        // The kind of value a setting of a tool's table takes (its key the
        // Add-On's), from the "settings" of InputOptions.json; Json when the
        // table has none for it.
        public static SchemaKind SettingKind(
            string tool,
            string key)
        {
            var name = Table["settings"]?[tool]?[key]?.ToString();
            return name != null && Enum.TryParse(name, out SchemaKind kind) ? kind : SchemaKind.Json;
        }

        // The options of the input, or null when it has none.
        public static InputOption Find(
            Component component,
            IGH_Param input)
        {
            var key = Normalize(component.OptionsKey(input));
            return FixedOptions(component.OptionsCommand, key) ??
                   ProjectList(component, key);
        }

        private static InputOption FixedOptions(
            string command,
            string key)
        {
            if (string.IsNullOrEmpty(command) ||
                !(Table["commands"]?[command]?[key] is JToken values))
            {
                return null;
            }

            // A long list a shared definition holds: "#ElementType".
            if (values.Type == JTokenType.String &&
                values.ToString().StartsWith("#"))
            {
                values = Table["lists"]?[values.ToString().Substring(1)];
            }

            if (!(values is JArray array) || array.Count == 0)
            {
                return null;
            }

            return new InputOption
            {
                Source = OptionSource.Fixed,
                Values = array.Select(v => v.ToString()).ToList()
            };
        }

        // The attribute types whose name an input may start with, the longest
        // first (operationprofile before profile, layercombination before layer).
        private static readonly string[][] AttributeNames =
        {
            new[] { "buildingmaterial", "BuildingMaterial" },
            new[] { "operationprofile", "OperationProfile" },
            new[] { "layercombination", "LayerCombination" },
            new[] { "zonecategory", "ZoneCategory" },
            new[] { "composite", "Composite" },
            new[] { "mepsystem", "MEPSystem" },
            new[] { "pentable", "PenTable" },
            new[] { "linetype", "Line" },
            new[] { "profile", "Profile" },
            new[] { "surface", "Surface" },
            new[] { "layer", "Layer" },
            new[] { "fill", "Fill" }
        };

        private static readonly Regex AttributeInput = new Regex(
            "(" + string.Join("|", AttributeNames.Select(a => a[0])) + ")(attribute)?(id|index|name)$");

        // Inputs whose name is that of an item to make, not one the project has.
        private static readonly HashSet<string> NewNames = new HashSet<string>
        {
            "CreateFavorite.favoritename"
        };

        private static InputOption ProjectList(
            Component component,
            string key)
        {
            if (key.EndsWith("floorindex") ||
                key.EndsWith("storyindex") ||
                key == "floorind")
            {
                return new InputOption { Source = OptionSource.Stories, Gives = OptionValue.Index };
            }

            if ((key.EndsWith("favoritename") || key == "sourcefavorite") &&
                !NewNames.Contains(component.OptionsCommand + "." + key))
            {
                return new InputOption
                {
                    Source = OptionSource.Favorites,
                    ElementType = component.OptionsElementType,
                    Gives = OptionValue.Name
                };
            }

            if (key == "classificationsystemid")
            {
                return new InputOption { Source = OptionSource.ClassificationSystems, Gives = OptionValue.Guid };
            }

            var match = AttributeInput.Match(key);
            if (!match.Success)
            {
                return null;
            }

            var suffix = match.Groups[3].Value;
            return new InputOption
            {
                Source = OptionSource.Attributes,
                AttributeType = AttributeNames.First(a => a[0] == match.Groups[1].Value)[1],
                Gives = suffix == "id" ? OptionValue.Guid
                    : suffix == "index" ? OptionValue.Index
                    : OptionValue.Name
            };
        }

        // The element type a command or component name is about: CreateWalls,
        // ModifyWalls and Walls give Wall; null when it names none.
        public static string ElementTypeOf(
            string name)
        {
            if (string.IsNullOrEmpty(name))
            {
                return null;
            }

            var stem = Regex.Replace(name, "^(Create|Modify|Recreate|Get|Set)", "");
            stem = Regex.Replace(stem, "(Details|Component)$", "");
            var key = Normalize(stem);
            foreach (var type in ElementTypes)
            {
                if (Normalize(type) == key)
                {
                    return type;
                }
            }
            return null;
        }
    }
}
