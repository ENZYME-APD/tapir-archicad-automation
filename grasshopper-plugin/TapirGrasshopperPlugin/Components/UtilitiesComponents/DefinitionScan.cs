using Grasshopper;
using Grasshopper.Kernel;
using Grasshopper.Kernel.Special;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Reflection;
using TapirGrasshopperPlugin.Components.DesignToolsComponents;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ArchiCad;

namespace TapirGrasshopperPlugin.Components.UtilitiesComponents
{
    // What the Export Python Script component reads from a definition: the
    // commands its Tapir components sent, the inputs the script asks for, and
    // notes on everything the script does not do as the definition does.
    public sealed class DefinitionScan
    {
        // The names Grasshopper gives these objects, which say nothing about
        // what the value is for: the input it is wired to names it instead.
        private static readonly HashSet<string> DefaultNickNames = new HashSet<string>(
            new[] { "", "Slider", "Number Slider", "Toggle", "Boolean Toggle", "List", "Value List", "Panel" },
            StringComparer.OrdinalIgnoreCase);

        // Text in a script component's code that shows it talks to Archicad.
        private static readonly string[] ArchicadMarkers =
        {
            "ExecuteAddOnCommand", "TapirCommand", "19723", "multiconn", "ACConnection", "archicad"
        };

        private readonly List<ExportNote> _notes = new List<ExportNote>();

        private DefinitionScan()
        {
        }

        public List<ScriptStep> Steps { get; private set; } = new List<ScriptStep>();

        public List<ScriptInput> Inputs { get; } = new List<ScriptInput>();

        // Warnings first.
        public List<ExportNote> Notes =>
            _notes.Where(x => x.IsWarning).Concat(_notes.Where(x => !x.IsWarning)).ToList();

        public int ComponentCount { get; private set; }

        public static DefinitionScan Run(
            GH_Document document,
            IGH_DocumentObject exporter,
            bool askForInputs)
        {
            var scan = new DefinitionScan();
            var objects = scan.AllObjects(document).ToList();
            var tapir = objects
                .OfType<Component>()
                .Where(x => !ReferenceEquals(x, exporter) && !x.Locked)
                .ToList();

            var inputPaths = new Dictionary<RecordedCommand, Dictionary<string, string>>();
            var inputSources = new HashSet<Guid>();
            if (askForInputs)
            {
                scan.CollectInputs(tapir, inputPaths, inputSources);
            }

            scan.Steps = tapir
                .SelectMany(component => component.CommandLog.Commands.Select(
                    command => new ScriptStep(
                        Label(component),
                        command,
                        inputPaths.TryGetValue(command, out var paths) ? paths : null)))
                .ToList();
            scan.ComponentCount = tapir.Count(x => x.CommandLog.Commands.Count > 0);

            scan.NoteDisabled(objects, exporter);
            scan.NoteNotRun(tapir);
            scan.NoteFailed(scan.Steps);
            scan.NoteOutOfDate(tapir);
            scan.NoteComputedValues(tapir, inputSources);
            scan.NoteOtherConnections(objects);
            return scan;
        }

        // Changes when what an export would write may change: a command sent,
        // a component added or removed, a slider moved.
        public static string Stamp(
            GH_Document document,
            IGH_DocumentObject exporter)
        {
            var scan = new DefinitionScan();
            var objects = scan.AllObjects(document).ToList();
            var lastCommand = objects
                .OfType<Component>()
                .SelectMany(x => x.CommandLog.Commands)
                .Select(x => x.Sequence)
                .DefaultIfEmpty(0)
                .Max();
            var values = objects
                .Where(x => !ReferenceEquals(x, exporter))
                .Select(x =>
                {
                    switch (x)
                    {
                        case GH_NumberSlider slider:
                            return slider.CurrentValue.ToString(CultureInfo.InvariantCulture);
                        case GH_BooleanToggle toggle:
                            return toggle.Value ? "1" : "0";
                        case GH_ValueList list:
                            return string.Join(",", list.SelectedItems.Select(i => i.Name));
                        case GH_Panel panel:
                            return panel.UserText;
                        case IGH_ActiveObject active:
                            return active.Locked ? "off" : "on";
                        default:
                            return null;
                    }
                })
                .Where(x => x != null);
            return lastCommand + "|" + objects.Count + "|" +
                   string.Join("|", values).GetHashCode().ToString(CultureInfo.InvariantCulture);
        }

        // The objects of the document and of the clusters in it.
        private IEnumerable<IGH_DocumentObject> AllObjects(
            GH_Document document)
        {
            foreach (var obj in document.Objects)
            {
                yield return obj;

                if (obj is GH_Cluster cluster && !cluster.Locked)
                {
                    var inner = cluster.Document(null);
                    if (inner == null)
                    {
                        _notes.Add(new ExportNote(
                            true,
                            $"The cluster '{cluster.NickName}' is locked with a password, so the Tapir " +
                            "components inside it are left out."));
                        continue;
                    }

                    foreach (var innerObject in AllObjects(inner))
                    {
                        yield return innerObject;
                    }
                }
            }
        }

        public static string Label(
            IGH_DocumentObject obj)
        {
            return obj.NickName == obj.Name || string.IsNullOrWhiteSpace(obj.NickName)
                ? obj.Name
                : $"{obj.NickName} ({obj.Name})";
        }

        private static bool TalksToArchicad(
            Component component)
        {
            return component is ArchicadExecutorComponent ||
                   component is ArchicadAccessorComponent ||
                   component is ElementToolComponent;
        }

        private void NoteDisabled(
            List<IGH_DocumentObject> objects,
            IGH_DocumentObject exporter)
        {
            foreach (var component in objects.OfType<Component>())
            {
                if (!ReferenceEquals(component, exporter) &&
                    component.Locked &&
                    TalksToArchicad(component))
                {
                    _notes.Add(new ExportNote(
                        false,
                        $"'{Label(component)}' is disabled, so it is left out."));
                }
            }
        }

        private void NoteNotRun(
            List<Component> tapir)
        {
            foreach (var component in tapir.Where(x =>
                         TalksToArchicad(x) && x.CommandLog.Commands.Count == 0))
            {
                if (component is ArchicadAccessorComponent)
                {
                    _notes.Add(new ExportNote(
                        false,
                        $"'{Label(component)}' has not read anything from Archicad yet (it has no " +
                        "input, or waits for Refresh), so it is not in the script."));
                }
                else
                {
                    _notes.Add(new ExportNote(
                        true,
                        $"'{Label(component)}' has not sent anything to Archicad yet, so it is not in " +
                        "the script. Press its Execute (or Create) button, then export again."));
                }
            }
        }

        private void NoteFailed(
            List<ScriptStep> steps)
        {
            foreach (var step in steps.Where(x =>
                         !x.Command.Succeeded ||
                         x.Command.Response?["error"] is JObject))
            {
                _notes.Add(new ExportNote(
                    true,
                    $"'{step.ComponentName}': {step.Command.Name} failed in Grasshopper, so it is " +
                    "only a comment in the script. Fix it, run it again and export again."));
            }
        }

        // A component whose commands are older than those of a Tapir
        // component it gets data from used that component's older answers:
        // the script cannot link them to the newer ones.
        private void NoteOutOfDate(
            List<Component> tapir)
        {
            foreach (var component in tapir)
            {
                var commands = component.CommandLog.Commands;
                if (commands.Count == 0)
                {
                    continue;
                }

                var last = commands.Max(x => x.Sequence);
                var upstream = new List<Component>();
                var computed = new List<IGH_DocumentObject>();
                var visited = new HashSet<Guid>();
                foreach (var input in component.Params.Input)
                {
                    Upstream(input, visited, upstream, computed);
                }

                var newer = upstream
                    .Where(x => x.CommandLog.Commands.Count > 0 &&
                                x.CommandLog.Commands.Min(c => c.Sequence) > last)
                    .ToList();
                if (newer.Count > 0)
                {
                    _notes.Add(new ExportNote(
                        true,
                        $"'{Label(component)}' last sent its commands before " +
                        $"{Names(newer.Cast<IGH_DocumentObject>())} ran again, so it used their older " +
                        "answers, which the script cannot follow. Press its Execute (or Refresh) " +
                        "button again, then export again."));
                }
            }
        }

        // The inputs of the components whose values other components
        // computed: the script has those values as they were.
        private void NoteComputedValues(
            List<Component> tapir,
            HashSet<Guid> inputSources)
        {
            foreach (var component in tapir.Where(x => x.CommandLog.Commands.Count > 0))
            {
                foreach (var input in component.Params.Input)
                {
                    if (input.SourceCount == 0 ||
                        input.Sources.All(x => inputSources.Contains(x.InstanceGuid)))
                    {
                        continue;
                    }

                    var upstream = new List<Component>();
                    var computed = new List<IGH_DocumentObject>();
                    Upstream(input, new HashSet<Guid>(), upstream, computed);
                    if (computed.Count == 0)
                    {
                        continue;
                    }

                    var plugins = computed
                        .Select(PluginOf)
                        .Where(x => x != null)
                        .Distinct()
                        .ToList();
                    var where = $"'{Label(component)}' › {input.NickName}";
                    var what = upstream.Count > 0
                        ? "The GUIDs it got from Tapir components are still taken from their answers, " +
                          "but which of them, and every other value, is fixed."
                        : "The script has the values they computed in this run.";
                    if (plugins.Count > 0)
                    {
                        _notes.Add(new ExportNote(
                            true,
                            $"{where} is computed by {string.Join(", ", plugins)} " +
                            $"({Names(computed)}), which the script does not run. {what} Export again " +
                            "after they change."));
                    }
                    else
                    {
                        _notes.Add(new ExportNote(
                            false,
                            $"{where} is computed by Grasshopper ({Names(computed)}). {what}"));
                    }
                }
            }
        }

        // Script components and other plugins' components that work on
        // Archicad themselves: what they do is not in the script.
        private void NoteOtherConnections(
            List<IGH_DocumentObject> objects)
        {
            foreach (var obj in objects)
            {
                if (obj is Component ||
                    obj is ValueList ||
                    (obj is IGH_ActiveObject active && active.Locked))
                {
                    continue;
                }

                if (IsArchicadConnector(obj))
                {
                    _notes.Add(new ExportNote(
                        true,
                        $"'{Label(obj)}' of {PluginOf(obj) ?? obj.Category} works on Archicad itself. " +
                        "Only the Tapir components' commands are exported, so what it does is not " +
                        "in the script."));
                }
                else if (IsScriptComponent(obj))
                {
                    var code = ReadCode(obj, 0);
                    if (code == null)
                    {
                        _notes.Add(new ExportNote(
                            false,
                            $"'{Label(obj)}' is a script component: if it talks to Archicad itself, " +
                            "that is not in the exported script."));
                    }
                    else if (ArchicadMarkers.Any(m =>
                                 code.IndexOf(m, StringComparison.OrdinalIgnoreCase) >= 0))
                    {
                        _notes.Add(new ExportNote(
                            true,
                            $"'{Label(obj)}' is a script component that talks to Archicad itself. " +
                            "Only the Tapir components' commands are exported, so what it sends is " +
                            "not in the script."));
                    }
                }
            }
        }

        private static bool IsArchicadConnector(
            IGH_DocumentObject obj)
        {
            var assembly = obj.GetType().Assembly.GetName().Name ?? "";
            if (assembly.StartsWith("TapirGrasshopperPlugin", StringComparison.Ordinal))
            {
                return false;
            }

            return new[] { obj.Category ?? "", assembly, PluginOf(obj) ?? "" }.Any(x =>
                x.IndexOf("archicad", StringComparison.OrdinalIgnoreCase) >= 0 ||
                x.IndexOf("graphisoft", StringComparison.OrdinalIgnoreCase) >= 0);
        }

        private static bool IsScriptComponent(
            IGH_DocumentObject obj)
        {
            if (!(obj is IGH_Component))
            {
                return false;
            }

            var type = obj.GetType().FullName ?? "";
            return new[] { "Python", "Script", "CSNET", "VBNET", "CSharp" }.Any(x =>
                type.IndexOf(x, StringComparison.OrdinalIgnoreCase) >= 0);
        }

        // The code of a script component, from the property its kind keeps
        // it in (GhPython: Code, the C# and VB components: ScriptSource), or
        // null when it cannot be read.
        private static string ReadCode(
            object obj,
            int depth)
        {
            if (obj == null || depth > 1)
            {
                return null;
            }

            foreach (var name in new[] { "Code", "ScriptCode", "SourceCode", "Text", "ScriptSource", "Script" })
            {
                var property = obj.GetType().GetProperty(
                    name,
                    BindingFlags.Public | BindingFlags.Instance);
                if (property == null || property.GetIndexParameters().Length > 0)
                {
                    continue;
                }

                object value;
                try
                {
                    value = property.GetValue(obj);
                }
                catch (Exception)
                {
                    continue;
                }

                if (value is string text)
                {
                    if (text.Length > 0)
                    {
                        return text;
                    }
                }
                else if (value != null && !(value is IGH_DocumentObject))
                {
                    var inner = ReadCode(value, depth + 1);
                    if (inner != null)
                    {
                        return inner;
                    }
                }
            }

            return null;
        }

        // The plugin of a component, as its library names itself; null for
        // Grasshopper's own components.
        private static string PluginOf(
            IGH_DocumentObject obj)
        {
            if (obj is GH_Cluster)
            {
                return null;
            }

            GH_AssemblyInfo info = null;
            try
            {
                info = Instances.ComponentServer?.FindAssemblyByObject(obj);
            }
            catch (Exception)
            {
            }

            if (info == null || info.IsCoreLibrary)
            {
                return null;
            }

            return string.IsNullOrWhiteSpace(info.Name) ? obj.Category : info.Name;
        }

        private static string Names(
            IEnumerable<IGH_DocumentObject> objects)
        {
            var names = objects.Select(x => x.NickName).Distinct().ToList();
            return names.Count <= 3
                ? string.Join(", ", names)
                : string.Join(", ", names.Take(3)) + $" and {names.Count - 3} more";
        }

        // The Tapir components an input gets data from, and the other
        // components on the way.
        private static void Upstream(
            IGH_Param input,
            HashSet<Guid> visited,
            List<Component> tapir,
            List<IGH_DocumentObject> computed)
        {
            foreach (var source in input.Sources)
            {
                var owner = source.Attributes?.GetTopLevel?.DocObject ?? source;
                if (!visited.Add(owner.InstanceGuid))
                {
                    continue;
                }

                switch (owner)
                {
                    case Component component:
                        tapir.Add(component);
                        break;
                    case IGH_Component other:
                        computed.Add(other);
                        foreach (var param in other.Params.Input)
                        {
                            Upstream(param, visited, tapir, computed);
                        }

                        break;
                    case IGH_Param param:
                        Upstream(param, visited, tapir, computed);
                        break;
                }
            }
        }

        // The sliders, toggles, value lists and panels wired straight into
        // the components, and where their values are in what each component
        // sent.
        private void CollectInputs(
            List<Component> components,
            Dictionary<RecordedCommand, Dictionary<string, string>> inputPaths,
            HashSet<Guid> inputSources)
        {
            var bySource = new Dictionary<Guid, ScriptInput>();

            foreach (var component in components)
            {
                var commands = component.CommandLog.Commands
                    .Where(x => x.Parameters != null)
                    .ToList();
                if (commands.Count == 0)
                {
                    continue;
                }

                foreach (var param in component.Params.Input)
                {
                    foreach (var source in param.Sources)
                    {
                        var input = Describe(source, param);
                        if (input == null)
                        {
                            continue;
                        }

                        // A panel's text may be a number the component sent
                        // as one.
                        var values = new List<JToken> { input.Value };
                        if (input.Kind == ScriptInput.Text &&
                            double.TryParse(
                                (string)input.Value,
                                NumberStyles.Float,
                                CultureInfo.InvariantCulture,
                                out var number))
                        {
                            values.Add(new JValue(number));
                        }

                        var found = false;
                        foreach (var value in values)
                        {
                            foreach (var command in commands)
                            {
                                var paths = ScriptInputMatcher.FindPaths(
                                    command.Parameters,
                                    value,
                                    new[] { param.Name, param.NickName, source.NickName });
                                if (paths.Count == 0)
                                {
                                    continue;
                                }

                                if (!bySource.TryGetValue(source.InstanceGuid, out var known))
                                {
                                    if (value != input.Value)
                                    {
                                        input.Kind = ScriptInput.Number;
                                        input.Value = value;
                                    }

                                    input.Name = UniqueName(input.Name, Inputs);
                                    bySource[source.InstanceGuid] = input;
                                    Inputs.Add(input);
                                    known = input;
                                }

                                if (!inputPaths.TryGetValue(command, out var commandPaths))
                                {
                                    commandPaths = new Dictionary<string, string>();
                                    inputPaths[command] = commandPaths;
                                }

                                foreach (var path in paths)
                                {
                                    commandPaths[path] = known.Name;
                                }

                                found = true;
                            }

                            if (found)
                            {
                                break;
                            }
                        }

                        if (found)
                        {
                            inputSources.Add(source.InstanceGuid);
                        }
                        else
                        {
                            _notes.Add(new ExportNote(
                                false,
                                $"'{input.Name}' is not asked for: '{Label(component)}' did not send " +
                                "its value as it is (a converted value, or one too common to place, " +
                                "such as true, 0 or 1), so the script has the value it sent."));
                        }
                    }
                }
            }
        }

        // What the script asks for in place of a source, with its value in
        // Grasshopper; null for a source that is not a slider, toggle, value
        // list or single-value panel.
        private static ScriptInput Describe(
            IGH_Param source,
            IGH_Param target)
        {
            var name = DefaultNickNames.Contains(source.NickName?.Trim() ?? "")
                ? target.NickName
                : source.NickName.Trim();

            switch (source)
            {
                case GH_NumberSlider slider:
                {
                    var accuracy = slider.Slider.Type;
                    var whole = accuracy != Grasshopper.GUI.Base.GH_SliderAccuracy.Float;
                    return new ScriptInput
                    {
                        Name = name,
                        Kind = whole ? ScriptInput.Integer : ScriptInput.Number,
                        Value = whole
                            ? new JValue((long)Math.Round(slider.CurrentValue))
                            : new JValue((double)slider.CurrentValue),
                        Minimum = (double)slider.Slider.Minimum,
                        Maximum = (double)slider.Slider.Maximum,
                        Step = accuracy == Grasshopper.GUI.Base.GH_SliderAccuracy.Even ||
                               accuracy == Grasshopper.GUI.Base.GH_SliderAccuracy.Odd
                            ? 2
                            : whole
                                ? 1
                                : Math.Pow(10, -slider.Slider.DecimalPlaces)
                    };
                }
                case GH_BooleanToggle toggle:
                    return new ScriptInput
                    {
                        Name = name,
                        Kind = ScriptInput.Boolean,
                        Value = new JValue(toggle.Value)
                    };
                case GH_ValueList list:
                {
                    var selected = list.SelectedItems;
                    if (selected.Count != 1)
                    {
                        return null;
                    }

                    var choices = list.ListItems
                        .Select(x => new ScriptChoice(x.Name, ToJson(x.Value)))
                        .ToList();
                    var value = ToJson(selected[0].Value);
                    if (value == null || choices.Any(x => x.Value == null))
                    {
                        return null;
                    }

                    return new ScriptInput
                    {
                        Name = name,
                        Kind = ScriptInput.Choice,
                        Value = value,
                        Choices = choices
                    };
                }
                case GH_Panel panel:
                {
                    var data = panel.VolatileData.AllData(true).ToList();
                    if (data.Count != 1 || data[0] == null)
                    {
                        return null;
                    }

                    return new ScriptInput
                    {
                        Name = name,
                        Kind = ScriptInput.Text,
                        Value = new JValue(data[0].ToString())
                    };
                }
                default:
                    return null;
            }
        }

        private static JToken ToJson(
            IGH_Goo goo)
        {
            switch (goo)
            {
                case GH_String text:
                    return new JValue(text.Value);
                case GH_Integer integer:
                    return new JValue(integer.Value);
                case GH_Number number:
                    return new JValue(number.Value);
                case GH_Boolean boolean:
                    return new JValue(boolean.Value);
                default:
                    return null;
            }
        }

        private static string UniqueName(
            string name,
            List<ScriptInput> inputs)
        {
            name = string.IsNullOrWhiteSpace(name) ? "Input" : name.Trim();
            var unique = name;
            for (var i = 2; inputs.Any(x => x.Name == unique); ++i)
            {
                unique = name + " " + i;
            }

            return unique;
        }
    }
}
