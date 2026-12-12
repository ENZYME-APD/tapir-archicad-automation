using Grasshopper.Kernel;
using Grasshopper.Kernel.Parameters;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Linq;
using TapirGrasshopperPlugin.Helps;

namespace TapirGrasshopperPlugin.Components.DesignToolsComponents
{
    // One panel of a tool's settings dialog as plain inputs, named as in the
    // dialog, and out the JSON the tool component takes for that panel
    // (Walls' GeometryAndPositioning_JSON). Only the inputs given are
    // written; each holds one value for all elements or one per element.
    // "Add options lists" puts drop-downs on the inputs with a choice.
    public class SettingsComponent : ToolSettingsComponentBase
    {
        public SettingsComponent()
            : base(
                "Settings",
                "The settings of one panel of an Archicad tool's settings dialog, as plain inputs named as " +
                "in the dialog. Connect the output to the tool component's input of the same name (Walls' " +
                "GeometryAndPositioning_JSON). Pick the tool and the panel in the component's menu; " +
                "Add options lists puts drop-downs on the inputs with a choice. An empty input leaves its " +
                "setting as it is; an input holds one value for all elements or one per element.")
        {
        }

        protected override bool WritableOnly => true;

        protected override IEnumerable<SettingParam> InputParams()
        {
            foreach (var field in PanelFields)
            {
                var kind = InputOptions.SettingKind(Tool, field.Set);
                yield return new SettingParam
                {
                    Param = SchemaCommand.CreateParam(kind, true),
                    Name = NameOf(field),
                    Description = SettingDescription(
                            field,
                            "One value for all elements or one per element; empty leaves it as it is.")
                        .WithTypeName(SchemaCommand.TypeName(kind, true, true)),
                    Access = GH_ParamAccess.list,
                    Optional = true
                };
            }
        }

        protected override IEnumerable<SettingParam> OutputParams()
        {
            yield return new SettingParam
            {
                Param = new Param_String(),
                Name = JsonName,
                Description = ($"The \"{Panel}\" settings as the {Tool} tool component's {JsonName} input " +
                               "takes them: one JSON object per element.").WithTypeName("textList"),
                Access = GH_ParamAccess.list
            };
        }

        protected override void SolveInstance(
            IGH_DataAccess da)
        {
            if (!CheckTable())
            {
                return;
            }

            var columns = new List<KeyValuePair<string, List<JToken>>>();
            var count = 0;
            for (var i = 0; i < Params.Input.Count; i++)
            {
                var input = Params.Input[i];
                var field = Table.Find(input.Name);
                if (field?.Set == null)
                {
                    continue;
                }

                var kind = InputOptions.SettingKind(Tool, field.Set);
                var values = SchemaCommand.ReadList(da, i, kind);
                if (values.Contains(null))
                {
                    this.AddError($"The {input.Name} input has a value that is not {SchemaCommand.Expected(kind)}.");
                    return;
                }
                if (values.Count == 0)
                {
                    continue;
                }

                columns.Add(new KeyValuePair<string, List<JToken>>(NameOf(field), values));
                count = Math.Max(count, values.Count);
            }

            foreach (var column in columns)
            {
                if (column.Value.Count > 1 && column.Value.Count != count)
                {
                    this.AddError(
                        $"{column.Key} has {column.Value.Count} values: give 1 for all elements or {count}, " +
                        "as many as the longest input.");
                    return;
                }
            }

            var items = new List<string>();
            for (var k = 0; k < count; k++)
            {
                var item = new JObject();
                foreach (var column in columns)
                {
                    var values = column.Value;
                    item[column.Key] = values[values.Count == 1 ? 0 : k].DeepClone();
                }
                items.Add(item.ToString(Formatting.None));
            }
            da.SetDataList(0, items);
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ToolSettings;

        public override Guid ComponentGuid =>
            new Guid("8d3f6b2e-5a71-4c9e-b0d4-3e7a19c26f58");
    }
}
