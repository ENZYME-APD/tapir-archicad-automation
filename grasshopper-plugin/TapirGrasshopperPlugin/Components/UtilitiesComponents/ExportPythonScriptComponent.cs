using Grasshopper.Kernel;
using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;
using TapirGrasshopperPlugin.Helps;

namespace TapirGrasshopperPlugin.Components.UtilitiesComponents
{
    // Writes what the definition's Tapir components sent to Archicad as a
    // Python script for the Tapir palette. The Script and Report outputs
    // follow the definition as it runs; Export saves the script.
    public class ExportPythonScriptComponent : ButtonComponent
    {
        private string _savedScript;
        private string _savedPath;
        private string _saveError;
        private string _lastStamp;
        private GH_Document _watched;

        public ExportPythonScriptComponent()
            : base(
                "Export Python Script",
                "Turns what the Tapir components of this definition sent to Archicad into a Python " +
                "script that the Tapir palette runs without Rhino. Run the definition (press its " +
                "Execute and Refresh buttons): Script shows the script and Report what it does not do " +
                "as the definition does, both kept up to date as the definition runs; Export saves it. " +
                "The sliders, toggles, value lists and panels wired straight into a Tapir component " +
                "become inputs the script asks for in a window in Archicad. GUIDs that an earlier " +
                "command answered, and what the user clicks or picks for a command that asks for it, " +
                "are taken from that command's answer when the script runs. What other components " +
                "computed, Grasshopper's own and other plugins', is written as the values it had.",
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
                "The Python script of the definition as it ran last.");
            OutText(
                "FilePath",
                "Where Export saves the script.");
            OutText(
                "Report",
                "What the script includes, what it asks for, and what it does not do as the " +
                "definition does.");
        }

        public override void AddedToDocument(
            GH_Document document)
        {
            base.AddedToDocument(document);
            Watch(document);
        }

        public override void RemovedFromDocument(
            GH_Document document)
        {
            Watch(null);
            base.RemovedFromDocument(document);
        }

        public override void DocumentContextChanged(
            GH_Document document,
            GH_DocumentContext context)
        {
            base.DocumentContextChanged(document, context);
            Watch(context == GH_DocumentContext.Close || context == GH_DocumentContext.Unloaded
                ? null
                : document);
        }

        private void Watch(
            GH_Document document)
        {
            if (_watched == document)
            {
                return;
            }

            if (_watched != null)
            {
                _watched.SolutionEnd -= OnSolutionEnd;
            }

            _watched = document;
            if (_watched != null)
            {
                _watched.SolutionEnd += OnSolutionEnd;
            }
        }

        // The other components run in the same solution as this one, some
        // after it, so the preview is brought up to date once the solution
        // ends, when anything it reads has changed.
        private void OnSolutionEnd(
            object sender,
            GH_SolutionEventArgs e)
        {
            var document = OnPingDocument();
            if (document == null || !ReferenceEquals(sender, document) || Locked)
            {
                return;
            }

            var stamp = DefinitionScan.Stamp(document, this);
            if (stamp == _lastStamp)
            {
                return;
            }

            _lastStamp = stamp;
            document.ScheduleSolution(1, d => ExpireSolution(false));
        }

        protected override void SolveInstance(
            IGH_DataAccess da)
        {
            var document = OnPingDocument();
            if (document == null)
            {
                return;
            }

            var export = Build(
                document,
                da.GetOptional<string>(0, null),
                da.GetOptional<string>(1, null),
                da.GetOptional(2, true));
            _lastStamp = DefinitionScan.Stamp(document, this);

            foreach (var note in export.Scan.Notes)
            {
                AddRuntimeMessage(
                    note.IsWarning ? GH_RuntimeMessageLevel.Warning : GH_RuntimeMessageLevel.Remark,
                    note.Text);
            }

            string state;
            if (_saveError != null && _savedPath == export.FilePath)
            {
                this.AddError(_saveError);
                state = "Not saved: " + _saveError;
            }
            else if (_savedPath == export.FilePath && _savedScript == export.Script)
            {
                state = "Saved to " + export.FilePath + ".";
            }
            else if (_savedPath == export.FilePath)
            {
                state = "The definition changed since it was saved: press Export to save it again.";
            }
            else
            {
                state = "Not saved yet: press Export to save it to " + export.FilePath + ".";
            }

            AddRuntimeMessage(GH_RuntimeMessageLevel.Remark, state);
            Message = export.Scan.Steps.Count == 0
                ? "Nothing to export"
                : $"{export.Scan.Steps.Count} commands";

            da.SetData(0, export.Script);
            da.SetData(1, export.FilePath);
            da.SetData(2, Report(export, state));
        }

        public override void OnCapsuleButtonPressed(
            int buttonIndex)
        {
            var document = OnPingDocument();
            if (document == null)
            {
                return;
            }

            var export = Build(
                document,
                ReadText(0),
                ReadText(1),
                ReadBoolean(2, true));
            _savedPath = export.FilePath;
            _saveError = null;
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(export.FilePath));
                File.WriteAllText(
                    export.FilePath,
                    export.Script,
                    new UTF8Encoding(false));
                _savedScript = export.Script;
            }
            catch (Exception e)
            {
                _savedScript = null;
                _saveError = e.Message;
            }

            ExpireSolution(true);
        }

        protected override void AppendAdditionalComponentMenuItems(
            ToolStripDropDown menu)
        {
            base.AppendAdditionalComponentMenuItems(menu);
            var folder = _savedPath == null ? null : Path.GetDirectoryName(_savedPath);
            Menu_AppendItem(
                menu,
                "Open the folder of the saved script",
                (sender, e) => OpenFolder(folder),
                folder != null && Directory.Exists(folder));
        }

        private static void OpenFolder(
            string folder)
        {
            try
            {
                Process.Start(new ProcessStartInfo { FileName = folder, UseShellExecute = true });
            }
            catch (Exception)
            {
            }
        }

        private sealed class Export
        {
            public DefinitionScan Scan;
            public string Script;
            public string FilePath;
        }

        private Export Build(
            GH_Document document,
            string filePath,
            string title,
            bool askForInputs)
        {
            var scan = DefinitionScan.Run(document, this, askForInputs);
            var definitionName = string.IsNullOrEmpty(document.FilePath)
                ? null
                : Path.GetFileNameWithoutExtension(document.FilePath);

            return new Export
            {
                Scan = scan,
                Script = PythonScriptWriter.Write(
                    scan.Steps,
                    Trimmed(title) ?? definitionName ?? "Grasshopper Export",
                    string.IsNullOrEmpty(document.FilePath)
                        ? null
                        : Path.GetFileName(document.FilePath),
                    scan.Inputs,
                    scan.Notes),
                FilePath = ResolveFilePath(
                    Trimmed(filePath),
                    definitionName ?? "Grasshopper Export")
            };
        }

        private static string Report(
            Export export,
            string state)
        {
            var scan = export.Scan;
            var sb = new StringBuilder();
            sb.AppendLine(state);
            sb.AppendLine(
                scan.Steps.Count == 0
                    ? "No Tapir component has sent a command yet: run the definition."
                    : $"The script sends {scan.Steps.Count} commands of {scan.ComponentCount} " +
                      "Tapir components, in the order they were sent.");
            sb.AppendLine(
                scan.Inputs.Count == 0
                    ? "It asks for no inputs."
                    : "It asks for: " + string.Join(", ", scan.Inputs.Select(x => x.Name)) + ".");

            var warnings = scan.Notes.Where(x => x.IsWarning).ToList();
            if (warnings.Count > 0)
            {
                sb.AppendLine();
                sb.AppendLine("Warnings (also written at the top of the script):");
                foreach (var note in warnings)
                {
                    sb.AppendLine("- " + note.Text);
                }
            }

            var remarks = scan.Notes.Where(x => !x.IsWarning).ToList();
            if (remarks.Count > 0)
            {
                sb.AppendLine();
                sb.AppendLine("Notes:");
                foreach (var note in remarks)
                {
                    sb.AppendLine("- " + note.Text);
                }
            }

            return sb.ToString().TrimEnd();
        }

        // The button is pressed outside a solution, so the inputs are read
        // from the data they hold.
        private string ReadText(
            int index)
        {
            return Params.Input[index].VolatileData.AllData(true)
                .Select(x => x?.ToString())
                .FirstOrDefault(x => !string.IsNullOrWhiteSpace(x));
        }

        private bool ReadBoolean(
            int index,
            bool defaultValue)
        {
            var text = ReadText(index);
            return text == null ? defaultValue : !string.Equals(text, "False", StringComparison.OrdinalIgnoreCase);
        }

        private static string Trimmed(
            string text)
        {
            return string.IsNullOrWhiteSpace(text) ? null : text.Trim();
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
