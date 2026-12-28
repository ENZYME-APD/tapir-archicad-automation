using GH_IO.Serialization;
using Grasshopper.Kernel;
using Grasshopper.Kernel.Parameters;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows.Forms;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ToolSettings;

namespace TapirGrasshopperPlugin.Components.DesignToolsComponents
{
    // An input or output the Settings components register.
    public class SettingParam
    {
        public IGH_Param Param;
        public string Name;
        public string Description;
        public GH_ParamAccess Access;
        public bool Optional;
    }

    // The base of Settings and Read Settings: one panel of an Archicad tool's
    // settings dialog as plain inputs or outputs, one per setting, named as
    // in the dialog. They are built from the tool's ToolSettings/<Tool>.json,
    // the table the tool components build their JSON from, and the kind of
    // each value (number, story index, attribute Guid, ...) from the
    // "settings" of Resources/InputOptions.json. The tool and the panel are
    // chosen in the component's menu and saved with it; Grasshopper saves and
    // restores the inputs and outputs themselves (IGH_VariableParameterComponent).
    public abstract class ToolSettingsComponentBase : Component, IGH_VariableParameterComponent
    {
        private const string DefaultTool = "Wall";
        private const string DefaultPanel = "Geometry and Positioning";

        private string _tool = DefaultTool;
        private string _panel = DefaultPanel;

        protected ToolSettingsComponentBase(
            string name,
            string description)
            : base(
                name,
                description,
                GroupNames.DesignTools)
        {
            UpdateMessage();
        }

        protected string Tool => _tool;

        protected string Panel => _panel;

        protected ToolSettingsTable Table => ToolSettingsTable.Get(_tool);

        // Settings shows only what the tool's commands can write; Read Settings
        // also what Archicad only reads.
        protected abstract bool WritableOnly { get; }

        protected List<ToolSettingsField> PanelFields =>
            Table.FieldsOf(_panel).Where(f => !WritableOnly || f.Set != null).ToList();

        // The JSON key and input or output name of a setting: its label in
        // the dialog, else the Add-On's name. The tool components take both.
        protected static string NameOf(
            ToolSettingsField field) => field.Key(true);

        // The panel's JSON input of the tool components: GeometryAndPositioning_JSON.
        protected string JsonName => ElementToolComponent.GroupParamName(_panel);

        protected string SettingDescription(
            ToolSettingsField field,
            string text)
        {
            var place = string.IsNullOrEmpty(field.Subgroup)
                ? $"the \"{_panel}\" panel"
                : $"\"{field.Subgroup}\" on the \"{_panel}\" panel";
            var name = string.IsNullOrEmpty(field.Label)
                ? " It has no label from the dialog yet, so it keeps the Add-On's name."
                : "";
            return $"{NameOf(field)}: {place} of the {_tool} settings dialog ({field.Set ?? field.Get}). {text}{name}";
        }

        protected abstract IEnumerable<SettingParam> InputParams();

        protected abstract IEnumerable<SettingParam> OutputParams();

        protected override void AddInputs()
        {
            foreach (var p in SafeParams(InputParams))
            {
                AddInputParameter(p.Param, p.Name, p.Description, p.Access, p.Optional);
            }
        }

        protected override void AddOutputs()
        {
            foreach (var p in SafeParams(OutputParams))
            {
                AddOutputParameter(p.Param, p.Name, p.Description, p.Access);
            }
        }

        // A table that cannot be read (a tool no longer in the plugin) gives
        // no parameters, and the solution says why.
        private static IEnumerable<SettingParam> SafeParams(
            Func<IEnumerable<SettingParam>> make)
        {
            try
            {
                return make().ToList();
            }
            catch (InvalidOperationException)
            {
                return new List<SettingParam>();
            }
        }

        // Replaces every input and output after the tool or the panel changed.
        // Wires to an input or output of the same name are kept.
        private void Rebuild()
        {
            var sources = Params.Input.ToDictionary(p => p.Name, p => p.Sources.ToList());
            var recipients = Params.Output.ToDictionary(p => p.Name, p => p.Recipients.ToList());

            foreach (var p in Params.Input.ToList())
            {
                Params.UnregisterInputParameter(p, true);
            }
            foreach (var p in Params.Output.ToList())
            {
                Params.UnregisterOutputParameter(p, true);
            }

            foreach (var spec in SafeParams(InputParams))
            {
                Prepare(spec);
                Params.RegisterInputParam(spec.Param);
                if (sources.TryGetValue(spec.Name, out var wired))
                {
                    foreach (var source in wired)
                    {
                        spec.Param.AddSource(source);
                    }
                }
            }
            foreach (var spec in SafeParams(OutputParams))
            {
                Prepare(spec);
                Params.RegisterOutputParam(spec.Param);
                if (recipients.TryGetValue(spec.Name, out var wired))
                {
                    foreach (var recipient in wired)
                    {
                        recipient.AddSource(spec.Param);
                    }
                }
            }

            Params.OnParametersChanged();
            UpdateMessage();
            ExpireSolution(true);
        }

        private static void Prepare(
            SettingParam spec)
        {
            spec.Param.Name = spec.Name;
            spec.Param.NickName = spec.Name;
            spec.Param.Description = spec.Description;
            spec.Param.Access = spec.Access;
            spec.Param.Optional = spec.Optional;
        }

        private void UpdateMessage()
        {
            Message = _tool + " › " + _panel;
        }

        // Says so when the saved tool or panel is not in the plugin's tables.
        protected bool CheckTable()
        {
            if (!ToolSettingsTable.Tools().Contains(_tool))
            {
                this.AddError($"The plugin has no settings table for the tool {_tool}: pick a tool in the menu.");
                return false;
            }
            if (!Table.Groups.Contains(_panel))
            {
                this.AddError($"The {_tool} settings dialog has no panel \"{_panel}\": pick a panel in the menu.");
                return false;
            }
            return true;
        }

        // -------------------------------------------------------- options --

        public override string OptionsCommand =>
            ToolSettingsTable.Tools().Contains(_tool) ? Table.CreateCommand : null;

        public override string OptionsElementType =>
            ToolSettingsTable.Tools().Contains(_tool) ? Table.ElementType : null;

        // An input is named after the dialog; its options are found by the
        // Add-On's key (buildingMaterialId, floorIndex, structureType).
        public override string OptionsKey(
            IGH_Param input)
        {
            if (!ToolSettingsTable.Tools().Contains(_tool))
            {
                return input.Name;
            }
            var field = Table.Find(input.Name);
            return field?.Set ?? field?.Get ?? input.Name;
        }

        // ----------------------------------------------------------- menu --

        protected override void AppendAdditionalComponentMenuItems(
            ToolStripDropDown menu)
        {
            Menu_AppendSeparator(menu);
            var tools = Menu_AppendItem(menu, "Tool");
            foreach (var tool in ToolSettingsTable.Tools())
            {
                var chosen = tool;
                Menu_AppendItem(tools.DropDown, tool, (s, e) => Choose(chosen, null), true, tool == _tool);
            }

            var panels = Menu_AppendItem(menu, "Panel");
            if (ToolSettingsTable.Tools().Contains(_tool))
            {
                foreach (var panel in Table.Groups)
                {
                    var chosen = panel;
                    Menu_AppendItem(panels.DropDown, panel, (s, e) => Choose(_tool, chosen), true, panel == _panel);
                }
            }

            base.AppendAdditionalComponentMenuItems(menu);
        }

        // A tool without the panel chosen gets its first panel.
        private void Choose(
            string tool,
            string panel)
        {
            if (tool == _tool && panel == _panel)
            {
                return;
            }
            RecordUndoEvent("Tool settings");
            _tool = tool;
            var groups = ToolSettingsTable.Get(tool).Groups;
            _panel = panel ?? (groups.Contains(_panel) ? _panel : groups.FirstOrDefault() ?? _panel);
            Rebuild();
        }

        // ----------------------------------------------------- saved file --

        public override bool Write(
            GH_IWriter writer)
        {
            writer.SetString("TapirTool", _tool);
            writer.SetString("TapirPanel", _panel);
            return base.Write(writer);
        }

        public override bool Read(
            GH_IReader reader)
        {
            if (reader.ItemExists("TapirTool"))
            {
                _tool = reader.GetString("TapirTool");
            }
            if (reader.ItemExists("TapirPanel"))
            {
                _panel = reader.GetString("TapirPanel");
            }
            UpdateMessage();
            return base.Read(reader);
        }

        // ------------------------------- IGH_VariableParameterComponent --
        // The inputs and outputs follow the tool and the panel only: the user
        // neither adds nor removes one.

        public bool CanInsertParameter(
            GH_ParameterSide side,
            int index) => false;

        public bool CanRemoveParameter(
            GH_ParameterSide side,
            int index) => false;

        public IGH_Param CreateParameter(
            GH_ParameterSide side,
            int index) => new Param_GenericObject();

        public bool DestroyParameter(
            GH_ParameterSide side,
            int index) => true;

        public void VariableParameterMaintenance()
        {
        }
    }
}
