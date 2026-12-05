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
    // script's comments.
    public sealed class ScriptStep
    {
        public ScriptStep(
            string componentName,
            RecordedCommand command)
        {
            ComponentName = componentName;
            Command = command;
        }

        public string ComponentName { get; }

        public RecordedCommand Command { get; }
    }

    // Writes the commands the Tapir components of a definition sent as a
    // Python script for the Tapir palette, which sends the same commands with
    // multiconn_archicad, Tapir's Python client.
    //
    // The values are the ones the components sent. A GUID that an earlier
    // command answered (the walls a CreateWalls made, the elements a
    // GetSelectedElements found) is not written as text but taken from that
    // command's answer when the script runs, so the script works on the
    // elements it makes and finds itself, not on the ones Grasshopper made.
    // A whole list or object of such GUIDs that the earlier answer holds as it
    // is (the elements of GetSelectedElements passed on unchanged) is taken
    // from it whole, so it follows the answer's length too.
    public static class PythonScriptWriter
    {
        private const int LineWidth = 79;

        private static readonly Regex GuidPattern = new Regex(
            "^[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}$",
            RegexOptions.CultureInvariant);

        public static string Write(
            IEnumerable<ScriptStep> steps,
            string title,
            string source)
        {
            var ordered = steps
                .Where(x => x?.Command != null)
                .OrderBy(x => x.Command.Sequence)
                .ToList();

            // Where each value holding a GUID first appears in an answer:
            // its canonical text -> the step's number and the path in its
            // answer.
            var answers = new Dictionary<string, Reference>();
            var calls = new List<string>();
            var referencedSteps = new HashSet<int>();

            for (var i = 0; i < ordered.Count; ++i)
            {
                var number = i + 1;
                var command = ordered[i].Command;
                var parameters = command.Parameters == null
                    ? null
                    : ToPython(command.Parameters, answers, referencedSteps, 0, true);
                calls.Add(
                    (command.IsTapirCommand ? "tapir(" : "archicad(") +
                    JsonConvert.ToString(command.Name) +
                    (parameters == null ? "" : ", " + parameters) +
                    ")");

                if (Succeeded(command))
                {
                    IndexAnswer(command.Response, number, "", answers);
                }
            }

            var sb = new StringBuilder();
            WriteHeader(sb, ordered, title, source);

            if (ordered.Count == 0)
            {
                sb.Append(
                    "# The definition's Tapir components sent no commands to Archicad.\n" +
                    "# Run the definition (press the Execute and Refresh buttons) and\n" +
                    "# export it again.\n");
                return sb.ToString();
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
                if (referencedSteps.Contains(number))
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
            string source)
        {
            var readOnly = steps.All(x => x.Command.Name.StartsWith(
                "Get",
                StringComparison.Ordinal));
            title = string.IsNullOrWhiteSpace(title)
                ? "Grasshopper Export"
                : OneLine(title);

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
                title.Replace("\"\"\"", "'''").Replace("\\", "\\\\") + "\n" +
                "\n" +
                "Exported from the Grasshopper definition" +
                (string.IsNullOrWhiteSpace(source)
                    ? ""
                    : " " + OneLine(source).Replace("\"\"\"", "'''").Replace("\\", "\\\\")) +
                " by Tapir's\n" +
                "Export Python Script component. It sends the commands the definition's\n" +
                "Tapir components sent in their last run, in the same order and with the same\n" +
                "values. GUIDs that an earlier command answered are taken from its answer, so\n" +
                "the script works on the elements it makes and finds itself. What Grasshopper's\n" +
                "own components computed (geometry, math, filters) is written as the values\n" +
                "they had.\n" +
                "\"\"\"\n" +
                "\n" +
                "from multiconn_archicad import CoreCommands\n" +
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
                "    return core.post_command(\"API.\" + command, parameters)\n" +
                "\n");
        }

        private static string OneLine(
            string text)
        {
            return Regex.Replace(text ?? "", @"\s+", " ").Trim();
        }

        private sealed class Reference
        {
            public int Step;
            public string Path;
        }

        // Canonical text of a value: its compact JSON with GUIDs in upper
        // case, as Archicad answers them; null when the value holds no GUID,
        // which is never linked (a 0 or "Wall" in a request says nothing
        // about where it came from).
        private static string Canonical(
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
                        var value = Canonical(property.Value);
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
                        var value = Canonical(item);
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

        private static bool IsGuid(
            JValue value)
        {
            return value.Type == JTokenType.Guid ||
                   (value.Type == JTokenType.String &&
                    GuidPattern.IsMatch((string)value.Value));
        }

        private static void IndexAnswer(
            JToken token,
            int step,
            string path,
            Dictionary<string, Reference> answers)
        {
            if (token == null)
            {
                return;
            }

            var canonical = Canonical(token);
            if (canonical == null)
            {
                return;
            }

            // The first answer a value appears in is where it came from; a
            // later one only repeats it (GetDetailsOfElements answers the
            // GUIDs it was given).
            if (!answers.ContainsKey(canonical))
            {
                answers[canonical] = new Reference { Step = step, Path = path };
            }

            if (token is JObject obj)
            {
                foreach (var property in obj.Properties())
                {
                    IndexAnswer(
                        property.Value,
                        step,
                        path + "[" + JsonConvert.ToString(property.Name) + "]",
                        answers);
                }
            }
            else if (token is JArray array)
            {
                for (var i = 0; i < array.Count; ++i)
                {
                    IndexAnswer(
                        array[i],
                        step,
                        path + "[" + i + "]",
                        answers);
                }
            }
        }

        private static string ToPython(
            JToken token,
            Dictionary<string, Reference> answers,
            HashSet<int> referencedSteps,
            int indent,
            bool isParameters = false)
        {
            // The parameters themselves are written out, even when an answer
            // was the same, so the script shows what each command is sent.
            var canonical = isParameters ? null : Canonical(token);
            if (canonical != null &&
                answers.TryGetValue(canonical, out var reference))
            {
                referencedSteps.Add(reference.Step);
                return "r" + reference.Step + reference.Path;
            }

            switch (token)
            {
                case JObject obj:
                {
                    var items = obj.Properties()
                        .Select(p => JsonConvert.ToString(p.Name) + ": " +
                                     ToPython(p.Value, answers, referencedSteps, indent + 4))
                        .ToList();
                    return Container("{", items, "}", indent);
                }
                case JArray array:
                {
                    var items = array
                        .Select(x => ToPython(x, answers, referencedSteps, indent + 4))
                        .ToList();
                    return Container("[", items, "]", indent);
                }
                case JValue value:
                    return Literal(value);
                default:
                    return "None";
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
    }
}
