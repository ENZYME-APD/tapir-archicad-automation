using Grasshopper.Kernel;
using Grasshopper.Kernel.Special;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ArchiCad;

namespace TapirGrasshopperPlugin.Components.UtilitiesComponents
{
    // Writes what the definition's Tapir components sent to Archicad as a
    // Python script for the Tapir palette.
    public class ExportPythonScriptComponent : ButtonComponent
    {
        // The names Grasshopper gives these objects, which say nothing about
        // what the value is for: the input it is wired to names it instead.
        private static readonly HashSet<string> DefaultNickNames = new HashSet<string>(
            new[] { "", "Slider", "Number Slider", "Toggle", "Boolean Toggle", "List", "Value List", "Panel" },
            StringComparer.OrdinalIgnoreCase);

        private string _script;
        private string _filePath;
        private string _error;
        private string _summary;
        private List<string> _notes = new List<string>();
        private string _filePathInput;
        private string _titleInput;
        private bool _askForInputs = true;

        public ExportPythonScriptComponent()
            : base(
                "Export Python Script",
                "Writes the commands the Tapir components of this definition sent to Archicad, " +
                "in the order they sent them, as a Python script that the Tapir palette runs " +
                "without Grasshopper. Run the definition first (press its Execute and Refresh " +
                "buttons), then press Export. The sliders, toggles, value lists and panels wired " +
                "straight into a Tapir component become the script's inputs, which it asks for " +
                "in a window in Archicad. GUIDs that an earlier command answered (the elements a " +
                "Create command made, the selected elements) and what the user clicked or picked " +
                "for a command that asks for it are taken from that command's answer when the " +
                "script runs; everything else, including what Grasshopper's own components " +
                "computed, is written as the value it had. Components inside clusters and " +
                "disabled components are left out.",
                GroupNames.Utilities,
                "Export",
                40)
        {
        }

        protected override void AddInputs()
        {
            InText(
                "FilePath",
                "Where to save the script: a .py file or a folder. Empty: " +
                "Documents/Tapir/custom-scripts, which the Tapir palette lists, under the name " +
                "of the Grasshopper file.");
            InText(
                "Title",
                "The script's name, which the Tapir palette and its window show. Empty: the " +
                "name of the Grasshopper file.");
            InBoolean(
                "AskForInputs",
                "True: the sliders, toggles, value lists and panels wired straight into a Tapir " +
                "component become inputs that the script asks for in a window in Archicad " +
                "before it sends anything. False: their values are written into the script.",
                true);
            SetOptionality(new[] { 0, 1, 2 });
        }

        protected override void AddOutputs()
        {
            OutText(
                "Script",
                "The Python script of the last export.");
            OutText(
                "FilePath",
                "The file the last export saved the script to.");
        }

        protected override void SolveInstance(
            IGH_DataAccess da)
        {
            // Kept for the button, which is pressed outside a solution.
            _filePathInput = Trimmed(da.GetOptional<string>(0, null));
            _titleInput = Trimmed(da.GetOptional<string>(1, null));
            _askForInputs = da.GetOptional(2, true);

            if (_error != null)
            {
                this.AddError(_error);
            }
            else if (_summary != null)
            {
                AddRuntimeMessage(
                    GH_RuntimeMessageLevel.Remark,
                    _summary);
                foreach (var note in _notes)
                {
                    AddRuntimeMessage(
                        GH_RuntimeMessageLevel.Remark,
                        note);
                }
            }
            else
            {
                AddRuntimeMessage(
                    GH_RuntimeMessageLevel.Remark,
                    "Press Export to write the script.");
            }

            da.SetData(0, _script);
            da.SetData(1, _filePath);
        }

        public override void OnCapsuleButtonPressed(
            int buttonIndex)
        {
            _error = null;
            _summary = null;
            _notes = new List<string>();

            try
            {
                Export();
            }
            catch (Exception e)
            {
                _error = "The script could not be saved: " + e.Message;
            }

            ExpireSolution(true);
        }

        private void Export()
        {
            var document = OnPingDocument();
            if (document == null)
            {
                return;
            }

            var components = document.Objects
                .OfType<Component>()
                .Where(x => !ReferenceEquals(x, this) && !x.Locked)
                .ToList();

            var inputs = new List<ScriptInput>();
            var inputPaths = new Dictionary<RecordedCommand, Dictionary<string, string>>();
            if (_askForInputs)
            {
                CollectInputs(components, inputs, inputPaths);
            }

            var steps = components
                .SelectMany(component => component.CommandLog.Commands.Select(
                    command => new ScriptStep(
                        ComponentName(component),
                        command,
                        inputPaths.TryGetValue(command, out var paths) ? paths : null)))
                .ToList();

            var definitionName = string.IsNullOrEmpty(document.FilePath)
                ? null
                : Path.GetFileNameWithoutExtension(document.FilePath);
            var title = _titleInput ?? definitionName ?? "Grasshopper Export";

            _script = PythonScriptWriter.Write(
                steps,
                title,
                string.IsNullOrEmpty(document.FilePath)
                    ? null
                    : Path.GetFileName(document.FilePath),
                inputs);

            _filePath = ResolveFilePath(
                _filePathInput,
                definitionName ?? "Grasshopper Export");
            Directory.CreateDirectory(Path.GetDirectoryName(_filePath));
            File.WriteAllText(
                _filePath,
                _script,
                new UTF8Encoding(false));

            _summary = steps.Count == 0
                ? "No Tapir component has sent a command yet: run the definition, then export again."
                : $"{steps.Count} commands of " +
                  $"{steps.Select(x => x.ComponentName).Distinct().Count()} components saved to {_filePath}." +
                  (inputs.Count == 0
                      ? ""
                      : " The script asks for: " + string.Join(", ", inputs.Select(x => x.Name)) + ".");
        }

        // The sliders, toggles, value lists and panels wired straight into
        // the components, and where their values are in what each component
        // sent.
        private void CollectInputs(
            List<Component> components,
            List<ScriptInput> inputs,
            Dictionary<RecordedCommand, Dictionary<string, string>> inputPaths)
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

                                    input.Name = UniqueName(input.Name, inputs);
                                    bySource[source.InstanceGuid] = input;
                                    inputs.Add(input);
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

                        if (!found)
                        {
                            _notes.Add(
                                $"'{input.Name}' is written as a fixed value: {ComponentName(component)} " +
                                $"did not send its value as it is (a converted value, or one that is too " +
                                $"common to place, such as true, 0 or 1).");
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
                    var whole = slider.Slider.Type != Grasshopper.GUI.Base.GH_SliderAccuracy.Float;
                    return new ScriptInput
                    {
                        Name = name,
                        Kind = whole ? ScriptInput.Integer : ScriptInput.Number,
                        Value = whole
                            ? new JValue((long)Math.Round(slider.CurrentValue))
                            : new JValue((double)slider.CurrentValue),
                        Minimum = (double)slider.Slider.Minimum,
                        Maximum = (double)slider.Slider.Maximum,
                        Step = slider.Slider.Type == Grasshopper.GUI.Base.GH_SliderAccuracy.Even ||
                               slider.Slider.Type == Grasshopper.GUI.Base.GH_SliderAccuracy.Odd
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

        private static string Trimmed(
            string text)
        {
            return string.IsNullOrWhiteSpace(text) ? null : text.Trim();
        }

        private static string ComponentName(
            Component component)
        {
            return component.NickName == component.Name
                ? component.Name
                : $"{component.NickName} ({component.Name})";
        }

        private static string ResolveFilePath(
            string filePath,
            string definitionName)
        {
            var fileName = SafeFileName(definitionName) + ".py";
            if (string.IsNullOrEmpty(filePath))
            {
                return Path.Combine(CustomScriptsFolder(), fileName);
            }

            if (Directory.Exists(filePath) ||
                filePath.EndsWith(Path.DirectorySeparatorChar.ToString()) ||
                filePath.EndsWith(Path.AltDirectorySeparatorChar.ToString()))
            {
                return Path.Combine(filePath, fileName);
            }

            return filePath.EndsWith(".py", StringComparison.OrdinalIgnoreCase)
                ? filePath
                : filePath + ".py";
        }

        // Documents/Tapir/custom-scripts, the folder whose scripts the Tapir
        // palette lists (GetCustomScriptsFolder of the add-on). On a Mac .NET
        // gives the home folder, not Documents, for MyDocuments.
        private static string CustomScriptsFolder()
        {
            var documents = RuntimeInformation.IsOSPlatform(OSPlatform.OSX)
                ? Path.Combine(
                    Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),
                    "Documents")
                : Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
            return Path.Combine(documents, "Tapir", "custom-scripts");
        }

        private static string SafeFileName(
            string name)
        {
            var invalid = Path.GetInvalidFileNameChars();
            var safe = new string(name.Select(c => invalid.Contains(c) ? '_' : c).ToArray()).Trim();
            return safe.Length == 0 ? "Grasshopper Export" : safe;
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ExportPythonScript;

        public override Guid ComponentGuid =>
            new Guid("5D7C2B8E-3A41-4F6B-9E0D-8C1A72F4B693");
    }
}
