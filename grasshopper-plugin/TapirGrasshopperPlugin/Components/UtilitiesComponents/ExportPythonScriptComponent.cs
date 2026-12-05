using Grasshopper.Kernel;
using System;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
using TapirGrasshopperPlugin.Helps;

namespace TapirGrasshopperPlugin.Components.UtilitiesComponents
{
    // Writes what the definition's Tapir components sent to Archicad as a
    // Python script for the Tapir palette.
    public class ExportPythonScriptComponent : ButtonComponent
    {
        private string _script;
        private string _filePath;
        private string _error;
        private string _summary;
        private string _filePathInput;
        private string _titleInput;

        public ExportPythonScriptComponent()
            : base(
                "Export Python Script",
                "Writes the commands the Tapir components of this definition sent to Archicad, " +
                "in the order they sent them, as a Python script that the Tapir palette runs " +
                "without Grasshopper. Run the definition first (press its Execute and Refresh " +
                "buttons), then press Export. GUIDs that an earlier command answered (the " +
                "elements a Create command made, the selected elements) are taken from that " +
                "command's answer when the script runs; everything else, including what " +
                "Grasshopper's own components computed, is written as the value it had. " +
                "Components inside clusters and disabled components are left out.",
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
                "The script's name, which the Tapir palette shows. Empty: the name of the " +
                "Grasshopper file.");
            SetOptionality(new[] { 0, 1 });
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

            if (_error != null)
            {
                this.AddError(_error);
            }
            else if (_summary != null)
            {
                AddRuntimeMessage(
                    GH_RuntimeMessageLevel.Remark,
                    _summary);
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
            var steps = components
                .SelectMany(component => component.CommandLog.Commands.Select(
                    command => new ScriptStep(ComponentName(component), command)))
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
                    : Path.GetFileName(document.FilePath));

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
                  $"{steps.Select(x => x.ComponentName).Distinct().Count()} components saved to {_filePath}.";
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
