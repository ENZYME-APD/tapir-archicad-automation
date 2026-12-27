using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using TapirGrasshopperPlugin.Types.ArchiCad;

namespace TapirGrasshopperPlugin.Helps
{
    // A command recorded by a component, with the component's name for the
    // script's comments, and the values in its parameters that come from a
    // script input: the value's path in the parameters (JToken.Path) -> the
    // input's name.
    public sealed class ScriptStep
    {
        public ScriptStep(
            string componentName,
            RecordedCommand command,
            IReadOnlyDictionary<string, string> inputPaths = null)
        {
            ComponentName = componentName;
            Command = command;
            InputPaths = inputPaths ?? new Dictionary<string, string>();
        }

        public string ComponentName { get; }

        public RecordedCommand Command { get; }

        public IReadOnlyDictionary<string, string> InputPaths { get; }
    }

    // Something the exported script does not do as the definition does, or
    // that its user should know: a warning is also written into the script.
    public sealed class ExportNote
    {
        public ExportNote(
            bool isWarning,
            string text)
        {
            IsWarning = isWarning;
            Text = text;
        }

        public bool IsWarning { get; }

        public string Text { get; }
    }

    public sealed class ScriptChoice
    {
        public ScriptChoice(
            string label,
            JToken value)
        {
            Label = label;
            Value = value;
        }

        public string Label { get; }

        public JToken Value { get; }
    }

    // A value the script asks for in a window in Archicad before it sends
    // anything: a slider, toggle, value list or panel of the definition.
    public sealed class ScriptInput
    {
        public const string Number = "number";
        public const string Integer = "integer";
        public const string Boolean = "boolean";
        public const string Text = "text";
        public const string Choice = "choice";

        public string Name { get; set; }

        // One of the constants above.
        public string Kind { get; set; }

        // The value it had in Grasshopper, which the window shows first.
        public JToken Value { get; set; }

        public double? Minimum { get; set; }

        public double? Maximum { get; set; }

        public double? Step { get; set; }

        // The items of a Choice.
        public List<ScriptChoice> Choices { get; set; }
    }

    // Writes the commands the Tapir components of a definition sent as a
    // Python script for the Tapir palette, which sends the same commands with
    // multiconn_archicad, Tapir's Python client.
    //
    // The values are the ones the components sent, except:
    // - A value that came from a script input (a slider, toggle, value list or
    //   panel) is the value the user enters in the script's window.
    // - A GUID that an earlier command answered (the walls a CreateWalls made,
    //   the elements a GetSelectedElements found) is taken from that command's
    //   answer when the script runs, so the script works on the elements it
    //   makes and finds itself. A whole list or object of such GUIDs that the
    //   answer holds as it is is taken from it whole, so it follows the
    //   answer's length too.
    // - What the user clicked or picked for a command that asks for it
    //   (GetPointFromUser, PickLibraryPart, ...) is taken from that command's
    //   answer: a point by its coordinates, a polygon or list passed on
    //   unchanged as a whole, and a name it answered.
    public static class PythonScriptWriter
    {
        private const int LineWidth = 79;

        private static readonly Regex GuidPattern = new Regex(
            "^[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}$",
            RegexOptions.CultureInvariant);

        // Commands whose answer is what the user clicked or chose in Archicad.
        public static bool AsksTheUser(
            string commandName)
        {
            return commandName != null &&
                   (commandName.EndsWith("FromUser", StringComparison.Ordinal) ||
                    commandName.StartsWith("Pick", StringComparison.Ordinal));
        }

        public static string Write(
            IEnumerable<ScriptStep> steps,
            string title,
            string source,
            IList<ScriptInput> inputs = null,
            IList<ExportNote> notes = null)
        {
            var ordered = steps
                .Where(x => x?.Command != null)
                .OrderBy(x => x.Command.Sequence)
                .ToList();
            inputs = inputs ?? new List<ScriptInput>();
            title = string.IsNullOrWhiteSpace(title)
                ? "Grasshopper Export"
                : OneLine(title);

            var links = new Links();
            var calls = new List<string>();
            var usedInputs = new HashSet<string>();

            for (var i = 0; i < ordered.Count; ++i)
            {
                var number = i + 1;
                var step = ordered[i];
                var command = step.Command;
                var writer = new ValueWriter(links, step.InputPaths, usedInputs);
                var parameters = command.Parameters == null
                    ? null
                    : writer.Write(command.Parameters, 0, true);
                calls.Add(
                    (command.IsTapirCommand ? "tapir(" : "archicad(") +
                    JsonConvert.ToString(command.Name) +
                    (parameters == null ? "" : ", " + parameters) +
                    ")");

                if (Succeeded(command))
                {
                    links.AddAnswer(
                        command.Response,
                        number,
                        AsksTheUser(command.Name));
                }
            }

            // An input no command uses would only ask for nothing.
            var asked = inputs.Where(x => usedInputs.Contains(x.Name)).ToList();

            var sb = new StringBuilder();
            WriteHeader(sb, ordered, title, source, asked, notes);

            if (ordered.Count == 0)
            {
                sb.Append(
                    "\n" +
                    "# The definition's Tapir components sent no commands to Archicad.\n" +
                    "# Run the definition (press the Execute and Refresh buttons) and\n" +
                    "# export it again.\n");
                return sb.ToString();
            }

            if (asked.Count > 0)
            {
                sb.Append(
                    "\n" +
                    "inputs = ask_inputs(" + JsonConvert.ToString(title) + ")\n" +
                    "if inputs is None:\n" +
                    "    print(\"Cancelled: nothing was sent.\")\n" +
                    "    raise SystemExit(0)\n");
            }

            for (var i = 0; i < ordered.Count; ++i)
            {
                var number = i + 1;
                var step = ordered[i];
                sb.Append('\n');
                sb.Append(
                    "# " + number + ". " + OneLine(step.ComponentName) +
                    ": " + step.Command.Name + "\n");

                var call = calls[i];
                if (links.ReferencedSteps.Contains(number))
                {
                    call = "r" + number + " = " + call;
                }

                if (Succeeded(step.Command))
                {
                    sb.Append(call + "\n");
                }
                else
                {
                    var error = step.Command.ErrorMessage ??
                                ErrorOfAnswer(step.Command.Response) ??
                                "no message";
                    sb.Append(
                        "# It failed in Grasshopper (" + OneLine(error) +
                        "), so it is left out:\n");
                    foreach (var line in call.Split('\n'))
                    {
                        sb.Append("# " + line + "\n");
                    }
                }
            }

            sb.Append(
                "\nprint(\"" + ordered.Count(x => Succeeded(x.Command)) +
                " commands sent.\")\n");
            return sb.ToString();
        }

        // A Tapir command that fails as a whole still succeeds on the
        // connection, with nothing but an error in its answer, which
        // multiconn_archicad raises as an exception.
        private static bool Succeeded(
            RecordedCommand command)
        {
            return command.Succeeded &&
                   ErrorOfAnswer(command.Response) == null;
        }

        private static string ErrorOfAnswer(
            JObject response)
        {
            if (response == null ||
                !(response["error"] is JToken error) ||
                error.Type == JTokenType.Null)
            {
                return null;
            }

            return error is JObject errorObject
                ? errorObject["message"]?.ToString() ?? "no message"
                : error.ToString();
        }

        private static void WriteHeader(
            StringBuilder sb,
            List<ScriptStep> steps,
            string title,
            string source,
            List<ScriptInput> inputs,
            IList<ExportNote> notes)
        {
            var readOnly = steps.All(x => x.Command.Name.StartsWith(
                "Get",
                StringComparison.Ordinal));

            sb.Append(
                "# For uv, which runs the script: the Python version and the package it needs.\n" +
                "# /// script\n" +
                "# requires-python = \">=3.12,<3.15\"\n" +
                "# dependencies = [\"multiconn_archicad\"]\n" +
                "# ///\n" +
                "\n" +
                "# For the Tapir palette: what running the script can change.\n" +
                "# /// tapir\n" +
                "# changes = \"" + (readOnly ? "read-only" : "model") + "\"\n" +
                "# ///\n" +
                "\n" +
                "\"\"\"\n" +
                DocstringText(title) + "\n" +
                "\n" +
                "Exported from the Grasshopper definition" +
                (string.IsNullOrWhiteSpace(source) ? "" : " " + DocstringText(OneLine(source))) +
                " by Tapir's\n" +
                "Export Python Script component. It sends the commands the definition's\n" +
                "Tapir components sent in their last run, in the same order.\n" +
                (inputs.Count > 0
                    ? "\n" +
                      "It first asks for its inputs, the sliders, toggles, value lists and panels\n" +
                      "of the definition, in a window in Archicad.\n"
                    : "") +
                "\n" +
                "GUIDs that an earlier command answered are taken from its answer, so the\n" +
                "script works on the elements it makes and finds itself, and what a command\n" +
                "asks the user to click or pick is what the user clicks when the script runs.\n" +
                "What Grasshopper's own components computed (geometry, math, filters) is\n" +
                "written as the values they had.\n" +
                "\"\"\"\n");
            WriteWarnings(sb, notes);
            sb.Append(
                "\n" +
                (inputs.Count > 0 ? "import json\nimport os\nimport time\n\n" : "") +
                "from multiconn_archicad import CoreCommands\n");

            if (inputs.Count > 0)
            {
                sb.Append(
                    "\n" +
                    "# The script's inputs. The window shows these values first; change them\n" +
                    "# here to change what it offers.\n" +
                    "INPUTS = [\n");
                foreach (var input in inputs)
                {
                    sb.Append("    " + InputLiteral(input) + ",\n");
                }

                sb.Append("]\n");
            }

            sb.Append(
                "\n" +
                "# Connect to Archicad: the one whose Tapir palette started the script.\n" +
                "core = CoreCommands()\n" +
                "\n" +
                "\n" +
                "def tapir(command, parameters=None):\n" +
                "    \"\"\"Sends a Tapir command and returns its answer.\"\"\"\n" +
                "    return core.post_tapir_command(command, parameters)\n" +
                "\n" +
                "\n" +
                "def archicad(command, parameters=None):\n" +
                "    \"\"\"Sends an official Archicad command and returns its answer.\"\"\"\n" +
                "    return core.post_command(\"API.\" + command, parameters)\n");

            if (inputs.Count > 0)
            {
                sb.Append(AskInputs);
            }

            sb.Append("\n");
        }

        // The warnings, as comments under the docstring, for whoever reads or
        // runs the script.
        private static void WriteWarnings(
            StringBuilder sb,
            IList<ExportNote> notes)
        {
            var warnings = (notes ?? new List<ExportNote>())
                .Where(x => x.IsWarning)
                .ToList();
            if (warnings.Count == 0)
            {
                return;
            }

            sb.Append(
                "\n" +
                "# What this script does not do as the Grasshopper definition does:\n");
            foreach (var warning in warnings)
            {
                var prefix = "# - ";
                foreach (var line in Wrap(OneLine(warning.Text), LineWidth - 4))
                {
                    sb.Append(prefix + line + "\n");
                    prefix = "#   ";
                }
            }
        }

        private static IEnumerable<string> Wrap(
            string text,
            int width)
        {
            var line = new StringBuilder();
            foreach (var word in text.Split(' '))
            {
                if (line.Length > 0 && line.Length + 1 + word.Length > width)
                {
                    yield return line.ToString();
                    line.Clear();
                }

                if (line.Length > 0)
                {
                    line.Append(' ');
                }

                line.Append(word);
            }

            if (line.Length > 0)
            {
                yield return line.ToString();
            }
        }

        private static string DocstringText(
            string text)
        {
            return text.Replace("\\", "\\\\").Replace("\"\"\"", "\\\"\\\"\\\"");
        }

        private static string InputLiteral(
            ScriptInput input)
        {
            var item = new JObject
            {
                ["name"] = input.Name,
                ["kind"] = input.Kind,
                ["value"] = input.Value
            };
            if (input.Minimum.HasValue)
            {
                item["min"] = input.Minimum.Value;
            }

            if (input.Maximum.HasValue)
            {
                item["max"] = input.Maximum.Value;
            }

            if (input.Step.HasValue)
            {
                item["step"] = input.Step.Value;
            }

            if (input.Choices != null)
            {
                item["choices"] = new JArray(input.Choices.Select(c => new JObject
                {
                    ["label"] = c.Label,
                    ["value"] = c.Value
                }));
            }

            return new ValueWriter(new Links(), null, new HashSet<string>())
                .Write(item, 4, true);
        }

        private static string OneLine(
            string text)
        {
            return Regex.Replace(text ?? "", @"\s+", " ").Trim();
        }

        private static bool IsGuid(
            JValue value)
        {
            return value.Type == JTokenType.Guid ||
                   (value.Type == JTokenType.String &&
                    GuidPattern.IsMatch((string)value.Value));
        }

        // Canonical text of a value: its compact JSON with GUIDs in upper
        // case, as Archicad answers them; null when the value holds no GUID,
        // which is never linked by GUID (a 0 or "Wall" in a request says
        // nothing about where it came from).
        private static string GuidCanonical(
            JToken token)
        {
            switch (token)
            {
                case JObject obj:
                {
                    var parts = new List<string>();
                    var hasGuid = false;
                    foreach (var property in obj.Properties())
                    {
                        var value = GuidCanonical(property.Value);
                        hasGuid |= value != null;
                        parts.Add(
                            JsonConvert.ToString(property.Name) + ":" +
                            (value ?? property.Value.ToString(Formatting.None)));
                    }

                    return hasGuid ? "{" + string.Join(",", parts) + "}" : null;
                }
                case JArray array:
                {
                    var parts = new List<string>();
                    var hasGuid = false;
                    foreach (var item in array)
                    {
                        var value = GuidCanonical(item);
                        hasGuid |= value != null;
                        parts.Add(value ?? item.ToString(Formatting.None));
                    }

                    return hasGuid ? "[" + string.Join(",", parts) + "]" : null;
                }
                case JValue value when IsGuid(value):
                    return "\"" + value.ToString(CultureInfo.InvariantCulture)
                        .ToUpperInvariant() + "\"";
                default:
                    return null;
            }
        }

        // The x and y of a point, the key a clicked point is found by.
        private static string PointKey(
            JObject obj)
        {
            if (!(obj["x"] is JValue x) || !(obj["y"] is JValue y) ||
                !IsNumber(x) || !IsNumber(y))
            {
                return null;
            }

            var xValue = (double)x;
            var yValue = (double)y;

            // The origin is too common to say where a value came from.
            if (xValue == 0 && yValue == 0)
            {
                return null;
            }

            return xValue.ToString("R", CultureInfo.InvariantCulture) + "," +
                   yValue.ToString("R", CultureInfo.InvariantCulture);
        }

        private static bool IsNumber(
            JValue value)
        {
            return value.Type == JTokenType.Integer ||
                   value.Type == JTokenType.Float;
        }

        private sealed class Reference
        {
            public int Step;
            public string Path;
            public JToken Token;
        }

        // Where the values of the answers are, by the first answer each
        // appears in: that is where it came from, and a later one only repeats
        // it (GetDetailsOfElements answers the GUIDs it was given).
        private sealed class Links
        {
            private readonly Dictionary<string, Reference> _byGuids =
                new Dictionary<string, Reference>();

            // Of the answers of commands that ask the user.
            private readonly Dictionary<string, Reference> _byJson =
                new Dictionary<string, Reference>();
            private readonly Dictionary<string, Reference> _byPoint =
                new Dictionary<string, Reference>();
            private readonly Dictionary<string, Reference> _byText =
                new Dictionary<string, Reference>();

            public HashSet<int> ReferencedSteps { get; } = new HashSet<int>();

            public void AddAnswer(
                JToken answer,
                int step,
                bool asksTheUser)
            {
                Add(answer, step, "", null, asksTheUser);
            }

            // Only the text of a name, path or file the user picked is
            // linked: any other text (a type, a flag) is too common to say
            // where a value came from.
            private static bool IsPickedText(
                string key)
            {
                key = (key ?? "").ToLowerInvariant();
                return (key.EndsWith("name", StringComparison.Ordinal) &&
                        !key.Contains("type")) ||
                       key.EndsWith("path", StringComparison.Ordinal) ||
                       key.EndsWith("file", StringComparison.Ordinal) ||
                       key.EndsWith("folder", StringComparison.Ordinal);
            }

            private void Add(
                JToken token,
                int step,
                string path,
                string key,
                bool asksTheUser)
            {
                if (token == null)
                {
                    return;
                }

                var reference = new Reference { Step = step, Path = path, Token = token };
                var guids = GuidCanonical(token);
                if (guids != null && !_byGuids.ContainsKey(guids))
                {
                    _byGuids[guids] = reference;
                }

                if (asksTheUser && path.Length > 0)
                {
                    if (token is JContainer container && container.HasValues)
                    {
                        var json = token.ToString(Formatting.None);
                        if (!_byJson.ContainsKey(json))
                        {
                            _byJson[json] = reference;
                        }
                    }

                    if (token is JObject point &&
                        PointKey(point) is string pointKey &&
                        !_byPoint.ContainsKey(pointKey))
                    {
                        _byPoint[pointKey] = reference;
                    }

                    if (token is JValue text &&
                        text.Type == JTokenType.String &&
                        IsPickedText(key) &&
                        !IsGuid(text) &&
                        ((string)text.Value).Length >= 2 &&
                        !_byText.ContainsKey((string)text.Value))
                    {
                        _byText[(string)text.Value] = reference;
                    }
                }

                if (token is JObject obj)
                {
                    foreach (var property in obj.Properties())
                    {
                        Add(
                            property.Value,
                            step,
                            path + "[" + JsonConvert.ToString(property.Name) + "]",
                            property.Name,
                            asksTheUser);
                    }
                }
                else if (token is JArray array)
                {
                    for (var i = 0; i < array.Count; ++i)
                    {
                        Add(array[i], step, path + "[" + i + "]", key, asksTheUser);
                    }
                }
            }

            public string Find(
                JToken token)
            {
                Reference reference = null;
                var guids = GuidCanonical(token);
                if (guids != null)
                {
                    _byGuids.TryGetValue(guids, out reference);
                }

                if (reference == null && token is JContainer container && container.HasValues)
                {
                    _byJson.TryGetValue(token.ToString(Formatting.None), out reference);
                }

                if (reference == null &&
                    token is JValue text &&
                    text.Type == JTokenType.String)
                {
                    _byText.TryGetValue((string)text.Value, out reference);
                }

                if (reference == null)
                {
                    return null;
                }

                ReferencedSteps.Add(reference.Step);
                return "r" + reference.Step + reference.Path;
            }

            // The clicked point with the same x and y, which gives the values
            // of the keys it has (a point sent with a z of its own keeps it).
            public JObject FindPoint(
                JObject obj,
                out string path,
                out int step)
            {
                path = null;
                step = 0;
                var key = PointKey(obj);
                if (key == null ||
                    !_byPoint.TryGetValue(key, out var reference))
                {
                    return null;
                }

                path = "r" + reference.Step + reference.Path;
                step = reference.Step;
                return (JObject)reference.Token;
            }
        }

        private sealed class ValueWriter
        {
            private readonly Links _links;
            private readonly IReadOnlyDictionary<string, string> _inputPaths;
            private readonly HashSet<string> _usedInputs;

            public ValueWriter(
                Links links,
                IReadOnlyDictionary<string, string> inputPaths,
                HashSet<string> usedInputs)
            {
                _links = links;
                _inputPaths = inputPaths ?? new Dictionary<string, string>();
                _usedInputs = usedInputs;
            }

            // The parameters themselves are written out, even when an answer
            // was the same, so the script shows what each command is sent.
            public string Write(
                JToken token,
                int indent,
                bool isParameters = false)
            {
                if (!isParameters)
                {
                    if (_inputPaths.TryGetValue(token.Path, out var input))
                    {
                        _usedInputs.Add(input);
                        return "inputs[" + JsonConvert.ToString(input) + "]";
                    }

                    // A value an input gives inside it is the input's, not an
                    // answer's.
                    if (!HoldsInput(token) && _links.Find(token) is string reference)
                    {
                        return reference;
                    }
                }

                switch (token)
                {
                    case JObject obj:
                    {
                        if (!isParameters && !HoldsInput(token))
                        {
                            var point = _links.FindPoint(obj, out var pointPath, out var pointStep);
                            if (point != null)
                            {
                                _links.ReferencedSteps.Add(pointStep);
                                return Container(
                                    "{",
                                    obj.Properties().Select(p =>
                                        JsonConvert.ToString(p.Name) + ": " +
                                        (point[p.Name] is JValue clicked &&
                                         p.Value is JValue sent &&
                                         JToken.DeepEquals(clicked, sent)
                                            ? pointPath + "[" + JsonConvert.ToString(p.Name) + "]"
                                            : Write(p.Value, indent + 4))).ToList(),
                                    "}",
                                    indent);
                            }
                        }

                        var items = obj.Properties()
                            .Select(p => JsonConvert.ToString(p.Name) + ": " +
                                         Write(p.Value, indent + 4))
                            .ToList();
                        return Container("{", items, "}", indent);
                    }
                    case JArray array:
                    {
                        var items = array
                            .Select(x => Write(x, indent + 4))
                            .ToList();
                        return Container("[", items, "]", indent);
                    }
                    case JValue value:
                        return Literal(value);
                    default:
                        return "None";
                }
            }

            private bool HoldsInput(
                JToken token)
            {
                if (_inputPaths.Count == 0 || !(token is JContainer))
                {
                    return false;
                }

                var prefix = token.Path;
                return _inputPaths.Keys.Any(path =>
                    path.StartsWith(prefix, StringComparison.Ordinal) &&
                    path.Length > prefix.Length &&
                    (path[prefix.Length] == '.' || path[prefix.Length] == '['));
            }
        }

        // On one line when it fits, else one item per line.
        private static string Container(
            string open,
            List<string> items,
            string close,
            int indent)
        {
            if (items.Count == 0)
            {
                return open + close;
            }

            var oneLine = open + string.Join(", ", items) + close;
            if (!oneLine.Contains("\n") &&
                indent + oneLine.Length <= LineWidth)
            {
                return oneLine;
            }

            var inner = new string(' ', indent + 4);
            return open + "\n" +
                   string.Join(",\n", items.Select(x => inner + x)) + ",\n" +
                   new string(' ', indent) + close;
        }

        private static string Literal(
            JValue value)
        {
            switch (value.Type)
            {
                case JTokenType.Null:
                case JTokenType.Undefined:
                    return "None";
                case JTokenType.Boolean:
                    return (bool)value.Value ? "True" : "False";
                case JTokenType.Integer:
                    return System.Convert.ToString(value.Value, CultureInfo.InvariantCulture);
                case JTokenType.Float:
                {
                    var number = System.Convert.ToDouble(value.Value, CultureInfo.InvariantCulture);
                    if (double.IsNaN(number))
                    {
                        return "float(\"nan\")";
                    }

                    if (double.IsInfinity(number))
                    {
                        return number > 0 ? "float(\"inf\")" : "float(\"-inf\")";
                    }

                    var text = number.ToString("R", CultureInfo.InvariantCulture);
                    return text.IndexOfAny(new[] { '.', 'E' }) >= 0 ? text : text + ".0";
                }
                case JTokenType.String:
                    return JsonConvert.ToString((string)value.Value);
                case JTokenType.Date:
                    // An answer's date-like text, which Json.NET read as a date.
                    return JsonConvert.SerializeObject(value.Value);
                default:
                    return JsonConvert.ToString(
                        value.ToString(CultureInfo.InvariantCulture));
            }
        }

        // The window that asks for the inputs: a page in a Script UI palette
        // of Archicad (ShowScriptUI), built from INPUTS, which hands what the
        // user chose back with ACAPI.SubmitResult.
        private const string AskInputs = @"


def ask_inputs(title):
    """"""Asks for the inputs in a window in Archicad; None when it is closed.""""""
    page = INPUTS_PAGE.replace(""__INPUTS__"", json.dumps(INPUTS).replace(""</"", ""<\\/""))
    window = {""htmlContent"": page, ""title"": title, ""width"": 420, ""height"": 200,
              ""autoHeight"": True, ""zoomEnabled"": False}
    # The Tapir palette gives the script a window of its own.
    if os.environ.get(""TAPIR_SCRIPT_ID""):
        window[""scriptId""] = os.environ[""TAPIR_SCRIPT_ID""]
    shown = tapir(""ShowScriptUI"", window)
    while True:
        time.sleep(0.3)
        answer = tapir(""GetScriptUIResult"", {""uiId"": shown[""uiId""]})
        if answer.get(""hasResult""):
            return json.loads(answer[""result""])
        if not answer.get(""isOpen"", True):
            return None


INPUTS_PAGE = r""""""<!DOCTYPE html>
<html><head><meta charset=""utf-8"">
<style>
  body { font: 13px -apple-system, ""Segoe UI"", sans-serif; margin: 0; padding: 14px 16px;
         color: #222; background: #fff; }
  .field { margin-bottom: 12px; }
  .name { display: block; font-weight: 600; margin-bottom: 4px; }
  .row { display: flex; gap: 8px; align-items: center; }
  input[type=range] { flex: 1; }
  input[type=number] { width: 90px; }
  input[type=text], select { width: 100%; box-sizing: border-box; padding: 3px; }
  .buttons { display: flex; justify-content: flex-end; gap: 8px; margin-top: 16px; }
  button { padding: 5px 16px; }
  @media (prefers-color-scheme: dark) {
    body { color: #eee; background: #2b2b2b; }
    input, select, button { background: #3a3a3a; color: #eee; border: 1px solid #555; }
  }
</style></head>
<body>
<form id=""form""></form>
<div class=""buttons"">
  <button type=""button"" id=""cancel"">Cancel</button>
  <button type=""button"" id=""run"">Run</button>
</div>
<script>
var INPUTS = __INPUTS__;
var form = document.getElementById(""form"");
var read = [];
INPUTS.forEach(function (input) {
  var field = document.createElement(""div"");
  field.className = ""field"";
  var name = document.createElement(""label"");
  name.className = ""name"";
  name.textContent = input.name;
  field.appendChild(name);
  var row = document.createElement(""div"");
  row.className = ""row"";
  field.appendChild(row);
  var box;
  if (input.kind === ""boolean"") {
    box = document.createElement(""input"");
    box.type = ""checkbox"";
    box.checked = !!input.value;
    row.appendChild(box);
    read.push(function () { return box.checked; });
  } else if (input.kind === ""choice"") {
    box = document.createElement(""select"");
    input.choices.forEach(function (choice, i) {
      var option = document.createElement(""option"");
      option.value = i;
      option.textContent = choice.label;
      option.selected = JSON.stringify(choice.value) === JSON.stringify(input.value);
      box.appendChild(option);
    });
    row.appendChild(box);
    read.push(function () { return input.choices[box.selectedIndex].value; });
  } else if (input.kind === ""number"" || input.kind === ""integer"") {
    box = document.createElement(""input"");
    box.type = ""number"";
    box.value = input.value;
    box.step = input.step || (input.kind === ""integer"" ? 1 : ""any"");
    if (input.min !== undefined && input.max !== undefined) {
      var range = document.createElement(""input"");
      range.type = ""range"";
      range.min = box.min = input.min;
      range.max = box.max = input.max;
      range.step = box.step;
      range.value = input.value;
      range.oninput = function () { box.value = range.value; };
      box.oninput = function () { range.value = box.value; };
      row.appendChild(range);
    }
    row.appendChild(box);
    read.push(function () {
      var v = input.kind === ""integer"" ? parseInt(box.value, 10) : parseFloat(box.value);
      return isNaN(v) ? input.value : v;
    });
  } else {
    box = document.createElement(""input"");
    box.type = ""text"";
    box.value = input.value;
    row.appendChild(box);
    read.push(function () { return box.value; });
  }
  name.onclick = function () { box.focus(); };
  form.appendChild(field);
});
function run() {
  var values = {};
  INPUTS.forEach(function (input, i) { values[input.name] = read[i](); });
  ACAPI.SubmitResult(JSON.stringify(values)).then(function () { ACAPI.ClosePalette(); });
}
document.getElementById(""run"").onclick = run;
document.getElementById(""cancel"").onclick = function () { ACAPI.ClosePalette(); };
form.onsubmit = function (e) { e.preventDefault(); run(); };
document.addEventListener(""keydown"", function (e) {
  if (e.key === ""Enter"") { e.preventDefault(); run(); }
  if (e.key === ""Escape"") { ACAPI.ClosePalette(); }
});
</script>
</body></html>
""""""
";
    }
}
