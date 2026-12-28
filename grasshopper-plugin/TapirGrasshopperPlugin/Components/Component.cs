using Grasshopper.GUI;
using Grasshopper.GUI.Canvas;
using Grasshopper.Kernel;
using Grasshopper.Kernel.Attributes;
using Grasshopper.Kernel.Data;
using GH_IO.Serialization;
using Newtonsoft.Json.Linq;
using Rhino.Commands;
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Linq;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ArchiCad;
using TapirGrasshopperPlugin.Types.Generic;

namespace TapirGrasshopperPlugin.Components
{
    public interface IButtonComponent
    {
        void OnCapsuleButtonPressed(
            int buttonIndex);

        List<string> CapsuleButtonTexts { get; set; }
    }

    public class ButtonAttributes : GH_ComponentAttributes
    {
        #region Fields

        private List<bool> _isPressed;
        private List<RectangleF> _buttonBounds;
        private int _additionalWidth;

        #endregion Fields

        #region Constructor

        public ButtonAttributes(
            IGH_Component component,
            int buttonCount = 1,
            int additionalWidth = 0)
            : base(component)
        {
            _isPressed = new List<bool>(new bool[buttonCount]);
            _buttonBounds = new List<RectangleF>(new RectangleF[buttonCount]);
            _additionalWidth = additionalWidth;
        }

        #endregion Constructor

        #region Methods

        protected override void Layout()
        {
            base.Layout();

            var componentCapsule = GH_Convert.ToRectangle(Bounds);
            componentCapsule.Width += _additionalWidth;
            componentCapsule.Height += _buttonBounds.Count * 30;

            for (var i = 0; i < _buttonBounds.Count; ++i)
            {
                var buttonCapsule = componentCapsule;
                buttonCapsule.Y = buttonCapsule.Bottom - ((i + 1) * 30);
                buttonCapsule.Height = 30;
                buttonCapsule.Inflate(
                    -5,
                    -5);
                _buttonBounds[i] = buttonCapsule;
            }

            Bounds = componentCapsule;
        }

        protected override void Render(
            GH_Canvas canvas,
            Graphics graphics,
            GH_CanvasChannel channel)
        {
            base.Render(
                canvas,
                graphics,
                channel);

            if (channel == GH_CanvasChannel.Objects)
            {
                if (Owner is IButtonComponent buttonComponent)
                {
                    for (var i = 0; i < _buttonBounds.Count; ++i)
                    {
                        var buttonCapsule = GH_Capsule.CreateTextCapsule(
                            _buttonBounds[i],
                            _buttonBounds[i],
                            _isPressed[i] ? GH_Palette.Grey : GH_Palette.Black,
                            buttonComponent.CapsuleButtonTexts[i],
                            5,
                            0);
                        buttonCapsule.Render(
                            graphics,
                            Selected,
                            Owner.Locked,
                            false);
                        buttonCapsule.Dispose();
                    }
                }
            }
        }

        public override GH_ObjectResponse RespondToMouseDown(
            GH_Canvas sender,
            GH_CanvasMouseEvent e)
        {
            if (e.Button == MouseButtons.Left)
            {
                for (var i = 0; i < _buttonBounds.Count; ++i)
                {
                    if (_buttonBounds[i].Contains(e.CanvasLocation))
                    {
                        _isPressed[i] = true;
                        sender.Refresh();

                        return GH_ObjectResponse.Handled;
                    }
                }
            }

            return base.RespondToMouseDown(
                sender,
                e);
        }

        public override GH_ObjectResponse RespondToMouseUp(
            GH_Canvas sender,
            GH_CanvasMouseEvent e)
        {
            if (e.Button == MouseButtons.Left)
            {
                for (var i = 0; i < _buttonBounds.Count; ++i)
                {
                    if (_buttonBounds[i].Contains(e.CanvasLocation) &&
                        _isPressed[i] == true)
                    {
                        if (Owner is IButtonComponent buttonComponent)
                        {
                            buttonComponent.OnCapsuleButtonPressed(i);
                            _isPressed[i] = false;
                            sender.Refresh();
                        }

                        return GH_ObjectResponse.Release;
                    }
                }
            }

            return base.RespondToMouseUp(
                sender,
                e);
        }

        #endregion Methods
    }

    public abstract class Component : GH_Component
    {
        protected static bool AutoRefresh = true;
        public bool ManualRefreshRequested = false;
        protected static bool AutoExecute = false;
        public bool ManualExecuteRequested = false;

        protected GH_InputParamManager inManager;
        protected GH_OutputParamManager outManager;

        protected override void RegisterInputParams(
            GH_InputParamManager pm)
        {
            inManager = pm;
            AddInputs();
        }

        protected override void RegisterOutputParams(
            GH_OutputParamManager pm)
        {
            outManager = pm;
            AddOutputs();
            AddPassThroughOutput();
        }

        // ------------------------------------------- pass-through output --
        // A component that changes the elements it is given (MoveElements,
        // SetClassificationsOfElements, ...) hands them on unchanged in a last
        // output of the same name as its elements input. Components that change
        // the same elements can then be chained, and Grasshopper runs each one
        // after the one before it, which it does only along a wire.

        private static readonly string[] ElementParamNames = { "ElementGuids", "Elements", "ElementGuid" };

        // The names of the components that change the elements they get.
        private static readonly Regex ChangesElements = new Regex(
            "^(Set|Modify|Move|Rotate|Mirror|Apply|Change|Rename|Lock|Unlock|Attach|Detach|Add|Remove|" +
            "Release|Reserve|Grant|Highlight|Align|Connect|Disconnect|Trim|Recreate)[A-Z]");

        // Whether the component gets the pass-through output; by its name.
        protected virtual bool PassesElementsThrough => ChangesElements.IsMatch(Name ?? "");

        private string _passName;
        private IGH_Param _passOutput;

        private void AddPassThroughOutput()
        {
            if (!PassesElementsThrough ||
                this is IGH_VariableParameterComponent ||
                Params.Output.Any(p => ElementParamNames.Contains(p.Name)))
            {
                return;
            }

            var input = Params.Input.FirstOrDefault(p => ElementParamNames.Contains(p.Name));
            if (input == null)
            {
                return;
            }

            _passName = input.Name;
            outManager.AddGenericParameter(
                _passName,
                _passName,
                ($"The elements of the {_passName} input, handed on unchanged. Wire them into the next " +
                 "component that changes the same elements: Grasshopper then runs it after this one.")
                    .WithTypeName(input.Access == GH_ParamAccess.item ? "genericItem" : "genericList"),
                input.Access);
            _passOutput = Params.Output[Params.Output.Count - 1];
        }

        protected override void AfterSolveInstance()
        {
            base.AfterSolveInstance();
            var input = _passName == null ? null : Params.Input.FirstOrDefault(p => p.Name == _passName);
            if (input == null || _passOutput == null || !Params.Output.Contains(_passOutput))
            {
                return;
            }

            var data = input.VolatileData;
            foreach (GH_Path path in data.Paths)
            {
                _passOutput.AddVolatileDataList(path, data.get_Branch(path));
            }
        }

        // A definition saved before the component had the pass-through output
        // has no saved chunk for it, which Grasshopper reports as a corrupt
        // archive (GH_ComponentParamServer.Read reads output chunk i into
        // output i). So the outputs are read in the order they were saved, by
        // name, without the ones added since; then the order is put back.
        // Wires are stored with the inputs they go to, by the output's id, so
        // the order does not change them.
        public override bool Read(
            GH_IReader reader)
        {
            if (_passOutput == null || this is IGH_VariableParameterComponent)
            {
                return base.Read(reader);
            }

            var saved = new List<string>();
            for (var i = 0; reader.ChunkExists("param_output", i); i++)
            {
                var chunk = reader.FindChunk("param_output", i);
                saved.Add(chunk.ItemExists("Name") ? chunk.GetString("Name") : null);
            }

            var current = Params.Output.ToList();
            if (saved.SequenceEqual(current.Select(p => p.Name)))
            {
                return base.Read(reader);
            }

            // Every saved output must still be there; otherwise (a renamed
            // output) Grasshopper reads them as it always did.
            var inSavedOrder = new List<IGH_Param>();
            foreach (var name in saved)
            {
                var param = current.FirstOrDefault(p => p.Name == name && !inSavedOrder.Contains(p));
                if (param == null)
                {
                    return base.Read(reader);
                }
                inSavedOrder.Add(param);
            }

            foreach (var param in current)
            {
                Params.UnregisterOutputParameter(param, false);
            }
            foreach (var param in inSavedOrder)
            {
                Params.RegisterOutputParam(param);
            }

            try
            {
                return base.Read(reader);
            }
            finally
            {
                foreach (var param in Params.Output.ToList())
                {
                    Params.UnregisterOutputParameter(param, false);
                }
                foreach (var param in current)
                {
                    Params.RegisterOutputParam(param);
                }
                Params.OnParametersChanged();
            }
        }

        protected void AddAsSource<T>(
            GH_Document document,
            int index)
            where T : ValueList, new()
        {
            base.AddedToDocument(document);

            new T().AddAsSource(
                this,
                index);
        }

        protected virtual void AddInputs() { }
        protected virtual void AddOutputs() { }

        // ------------------------------------------------ options lists --

        // The command whose fixed input words the options lists offer: the
        // component's CommandName, which most components have.
        public virtual string OptionsCommand =>
            GetType().GetProperty("CommandName")?.GetValue(this, null) as string;

        // The key an input stands for, which its options are found by: its
        // name, unless the component names its inputs otherwise (the Settings
        // components name them after the dialog and give the Add-On's key).
        public virtual string OptionsKey(
            IGH_Param input) => input.Name;

        // The element type whose favorites a FavoriteName input lists; null
        // lists the favorites of every type.
        public virtual string OptionsElementType =>
            InputOptions.ElementTypeOf(OptionsCommand) ?? InputOptions.ElementTypeOf(Name);

        // "Add options lists" places a drop-down on each empty input that
        // takes fixed words or a project item (InputOptions), and "Add options
        // list" on the one chosen.
        protected override void AppendAdditionalComponentMenuItems(
            ToolStripDropDown menu)
        {
            base.AppendAdditionalComponentMenuItems(menu);

            var inputs = new List<KeyValuePair<int, InputOption>>();
            for (var i = 0; i < Params.Input.Count; i++)
            {
                var option = InputOptions.Find(this, Params.Input[i]);
                if (option != null)
                {
                    inputs.Add(new KeyValuePair<int, InputOption>(i, option));
                }
            }
            if (inputs.Count == 0)
            {
                return;
            }

            Menu_AppendSeparator(menu);
            var empty = inputs.Where(x => Params.Input[x.Key].SourceCount == 0).ToList();
            Menu_AppendItem(
                menu,
                "Add options lists",
                (s, e) => AddOptionsLists(empty),
                empty.Count > 0);
            var one = Menu_AppendItem(menu, "Add options list");
            foreach (var input in inputs)
            {
                var chosen = input;
                Menu_AppendItem(
                    one.DropDown,
                    Params.Input[input.Key].Name,
                    (s, e) => AddOptionsLists(new List<KeyValuePair<int, InputOption>> { chosen }),
                    Params.Input[input.Key].SourceCount == 0);
            }
        }

        private void AddOptionsLists(
            List<KeyValuePair<int, InputOption>> inputs)
        {
            foreach (var input in inputs)
            {
                var list = new UtilitiesComponents.ArchicadOptionsValueList();
                list.Configure(input.Value, Params.Input[input.Key].Name);
                list.AddAsSource(this, input.Key);
            }
        }

        // For SchemaCommand, which adds the inputs and outputs of the
        // components built from their command's schemas. An optional input
        // has no default value, so a command parameter left empty is left out.
        public int AddInputParameter(
            IGH_Param param,
            string name,
            string description,
            GH_ParamAccess access,
            bool optional)
        {
            var index = inManager.AddParameter(
                param,
                name,
                name,
                description,
                access);
            inManager[index].Optional = optional;
            return index;
        }

        public int AddOutputParameter(
            IGH_Param param,
            string name,
            string description,
            GH_ParamAccess access)
        {
            return outManager.AddParameter(
                param,
                name,
                name,
                description,
                access);
        }

        public Component(
            string name,
            string description,
            string subCategory)
            : base(
                name,
                name,
                description,
                "Tapir",
                subCategory)
        {
        }

        public void SetOptionality(
            int[] indices)
        {
            foreach (var index in indices)
            {
                SetOptionality(index);
            }
        }

        protected void SetOptionality(
            int index)
        {
            inManager[index].Optional = true;
        }

        public void InGeneric(
            string name,
            string description = "")
        {
            inManager.AddGenericParameter(
                name,
                name,
                description.WithTypeName("genericItem"),
                GH_ParamAccess.item);
        }

        public void OutGeneric(
            string name,
            string description = "")
        {
            outManager.AddGenericParameter(
                name,
                name,
                description.WithTypeName("genericItem"),
                GH_ParamAccess.item);
        }

        public void OutGenerics(
            string name,
            string description = "")
        {
            outManager.AddGenericParameter(
                name,
                name,
                description.WithTypeName("genericList"),
                GH_ParamAccess.list);
        }

        public void InGenerics(
            string name,
            string description = "")
        {
            inManager.AddGenericParameter(
                name,
                name,
                description.WithTypeName("genericList"),
                GH_ParamAccess.list);
        }

        public void InGenericTree(
            string name,
            string description = "")
        {
            inManager.AddGenericParameter(
                name,
                name,
                description.WithTypeName("genericTree"),
                GH_ParamAccess.tree);
        }

        public void OutGenericTree(
            string name,
            string description = "")
        {
            outManager.AddGenericParameter(
                name,
                name,
                description.WithTypeName("genericTree"),
                GH_ParamAccess.tree);
        }

        public void InVectors(
            string name,
            string description = "")
        {
            inManager.AddVectorParameter(
                name,
                name,
                description.WithTypeName("vectorList"),
                GH_ParamAccess.list);
        }

        public void OutVectors(
            string name,
            string description = "")
        {
            outManager.AddVectorParameter(
                name,
                name,
                description.WithTypeName("vectorList"),
                GH_ParamAccess.list);
        }

        public void InPoint(
            string name,
            string description = "")
        {
            inManager.AddPointParameter(
                name,
                name,
                description.WithTypeName("pointItem"),
                GH_ParamAccess.item);
        }

        public void InPoints(
            string name,
            string description = "")
        {
            inManager.AddPointParameter(
                name,
                name,
                description.WithTypeName("pointList"),
                GH_ParamAccess.list);
        }

        public void OutPoints(
            string name,
            string description = "")
        {
            outManager.AddPointParameter(
                name,
                name,
                description.WithTypeName("pointList"),
                GH_ParamAccess.list);
        }

        public void InNumber(
            string name,
            string description,
            double defaultValue)
        {
            inManager.AddNumberParameter(
                name,
                name,
                description.WithTypeName("numberItem"),
                GH_ParamAccess.item,
                defaultValue);
        }

        public void OutNumbers(
            string name,
            string description = "")
        {
            outManager.AddNumberParameter(
                name,
                name,
                description.WithTypeName("numberTree"),
                GH_ParamAccess.tree);
        }

        public void InNumbers(
            string name,
            string description = "")
        {
            inManager.AddNumberParameter(
                name,
                name,
                description.WithTypeName("numberList"),
                GH_ParamAccess.list);
        }

        public void OutNumberList(
            string name,
            string description = "")
        {
            outManager.AddNumberParameter(
                name,
                name,
                description.WithTypeName("numberList"),
                GH_ParamAccess.list);
        }

        public void OutColors(
            string name,
            string description = "")
        {
            outManager.AddColourParameter(
                name,
                name,
                description.WithTypeName("colorList"),
                GH_ParamAccess.list);
        }

        public void OutPointTree(
            string name,
            string description = "")
        {
            outManager.AddPointParameter(
                name,
                name,
                description.WithTypeName("pointTree"),
                GH_ParamAccess.tree);
        }

        public void InBoolean(
            string name,
            string description = "",
            bool defaultValue = false)
        {
            inManager.AddBooleanParameter(
                name,
                name,
                description.WithTypeName("booleanItem"),
                GH_ParamAccess.item,
                defaultValue);
        }

        public void InBooleans(
            string name,
            string description = "")
        {
            inManager.AddBooleanParameter(
                name,
                name,
                description.WithTypeName("booleanList"),
                GH_ParamAccess.list);
        }

        public void InBooleanTree(
            string name,
            string description = "")
        {
            inManager.AddBooleanParameter(
                name,
                name,
                description.WithTypeName("booleanTree"),
                GH_ParamAccess.tree);
        }

        public void OutBoolean(
            string name,
            string description = "")
        {
            outManager.AddBooleanParameter(
                name,
                name,
                description.WithTypeName("booleanItem"),
                GH_ParamAccess.item);
        }

        public void OutBooleans(
            string name,
            string description = "")
        {
            outManager.AddBooleanParameter(
                name,
                name,
                description.WithTypeName("booleanList"),
                GH_ParamAccess.list);
        }

        public void OutBooleanTree(
            string name,
            string description = "")
        {
            outManager.AddBooleanParameter(
                name,
                name,
                description.WithTypeName("booleanTree"),
                GH_ParamAccess.tree);
        }

        public void InInteger(
            string name,
            string description = "",
            int defaultValue = 0)
        {
            inManager.AddIntegerParameter(
                name,
                name,
                description.WithTypeName("integerItem"),
                GH_ParamAccess.item,
                defaultValue);
        }

        public void InIntegers(
            string name,
            string description = "")
        {
            inManager.AddIntegerParameter(
                name,
                name,
                description.WithTypeName("integerList"),
                GH_ParamAccess.list);
        }

        public void InIntegerTree(
            string name,
            string description = "")
        {
            inManager.AddIntegerParameter(
                name,
                name,
                description.WithTypeName("integerTree"),
                GH_ParamAccess.tree);
        }

        public void OutInteger(
            string name,
            string description = "")
        {
            outManager.AddIntegerParameter(
                name,
                name,
                description.WithTypeName("integerItem"),
                GH_ParamAccess.item);
        }

        public void OutIntegers(
            string name,
            string description = "")
        {
            outManager.AddIntegerParameter(
                name,
                name,
                description.WithTypeName("integerList"),
                GH_ParamAccess.list);
        }

        public void OutIntegerTree(
            string name,
            string description = "")
        {
            outManager.AddIntegerParameter(
                name,
                name,
                description.WithTypeName("integerTree"),
                GH_ParamAccess.tree);
        }

        public void InText(
            string name,
            string description = "")
        {
            inManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textItem"),
                GH_ParamAccess.item);
        }

        public void InTextWithDefault(
            string name,
            string description = "",
            string defaultValue = "")
        {
            inManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textItem"),
                GH_ParamAccess.item,
                defaultValue);
        }

        public void OutText(
            string name,
            string description = "")
        {
            outManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textItem"),
                GH_ParamAccess.item);
        }

        public void OutTexts(
            string name,
            string description = "")
        {
            outManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textList"),
                GH_ParamAccess.list);
        }

        // The commands report the failure of a single item in their
        // executionResults array instead of failing the whole call, so the
        // components have to hand those messages out - otherwise the failures
        // are swallowed silently.
        public void OutErrorMessages(
            string description =
                "Error message of each item (empty when the operation succeeded on it).")
        {
            OutTexts(
                "ErrorMessages",
                description);
        }

        public void OutTextTree(
            string name,
            string description = "")
        {
            outManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textTree"),
                GH_ParamAccess.tree);
        }

        public void InColor(
            string name,
            string description = "")
        {
            inManager.AddColourParameter(
                name,
                name,
                description.WithTypeName("colorItem"),
                GH_ParamAccess.item);
        }

        public void InColor(
            string name,
            string description,
            Color defaultValue)
        {
            inManager.AddColourParameter(
                name,
                name,
                description.WithTypeName("colorItem"),
                GH_ParamAccess.item,
                defaultValue);
        }

        public void InColors(
            string name,
            string description,
            Color defaultValue)
        {
            inManager.AddColourParameter(
                name,
                name,
                description.WithTypeName("colorList"),
                GH_ParamAccess.list,
                defaultValue);
        }

        public void InColorTree(
            string name,
            string description,
            Color defaultValue)
        {
            inManager.AddColourParameter(
                name,
                name,
                description.WithTypeName("colorTree"),
                GH_ParamAccess.tree);
        }

        public void OutColorTree(
            string name,
            string description = "")
        {
            outManager.AddColourParameter(
                name,
                name,
                description.WithTypeName("colorTree"),
                GH_ParamAccess.tree);
        }

        public void InTexts(
            string name,
            string description = "")
        {
            inManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textList"),
                GH_ParamAccess.list);
        }

        public void InTexts(
            string name,
            string defaultValue,
            string description = "")
        {
            inManager.AddTextParameter(
                name,
                name,
                description.WithTypeName("textList"),
                GH_ParamAccess.list,
                defaultValue);
        }

        public void OutBoxes(
            string name,
            string description = "")
        {
            outManager.AddBoxParameter(
                name,
                name,
                description.WithTypeName("boxList"),
                GH_ParamAccess.list);
        }

        public void OutCurves(
            string name,
            string description = "")
        {
            outManager.AddCurveParameter(
                name,
                name,
                description.WithTypeName("curveList"),
                GH_ParamAccess.list);
        }

        public void OutMeshes(
            string name,
            string description = "")
        {
            outManager.AddMeshParameter(
                name,
                name,
                description.WithTypeName("meshList"),
                GH_ParamAccess.list);
        }

        public void OutCurveTree(
            string name,
            string description = "")
        {
            outManager.AddCurveParameter(
                name,
                name,
                description.WithTypeName("curveTree"),
                GH_ParamAccess.tree);
        }

        // The commands this component sent in its last solution that sent
        // any, for the Export Python Script component.
        public CommandLog CommandLog { get; } = new CommandLog();

        protected override void BeforeSolveInstance()
        {
            base.BeforeSolveInstance();
            CommandLog.StartSolution();
        }

        public override void RemovedFromDocument(
            GH_Document document)
        {
            CommandLog.Clear();
            base.RemovedFromDocument(document);
        }

        protected CommandResponse ToArchicad(
            string commandName,
            JObject commandParameters)
        {
            var response = new ArchicadConnection(ConnectionSettings.Port)
                .SendCommand(
                    commandName,
                    commandParameters);
            CommandLog.Add(
                false,
                commandName,
                commandParameters,
                response);
            return response;
        }

        protected CommandResponse ToAddOn(
            string commandName,
            JObject commandParameters)
        {
            var response = new ArchicadConnection(ConnectionSettings.Port)
                .SendAddOnCommand(
                    "TapirCommand",
                    commandName,
                    commandParameters);

            // Recorded after sending, so without the null fields that
            // SendAddOnCommand leaves out.
            CommandLog.Add(
                true,
                commandName,
                commandParameters,
                response);
            return response;
        }

        protected bool TryGetCadResponse(
            string commandName,
            JObject commandParameters,
            Func<string, JObject, CommandResponse> sendCommand,
            out JObject response)
        {
            var cadResponse = sendCommand.Invoke(
                commandName,
                commandParameters);

            if (cadResponse.Succeeded)
            {
                response = cadResponse.Result;

                // A Tapir command that fails as a whole (for example one that
                // needs a newer Archicad) still succeeds on the connection,
                // with nothing but an error in its result.
                if (response != null &&
                    response.Count == 1 &&
                    response["error"] is JToken error &&
                    error.Type != JTokenType.Null)
                {
                    var message = error is JObject errorObject
                        ? errorObject["message"]?.ToString()
                        : error.ToString();
                    this.AddError(
                        string.IsNullOrEmpty(message)
                            ? $"The {commandName} command failed."
                            : message);
                    response = null;
                    return false;
                }

                return true;
            }
            else
            {
                this.AddError(cadResponse.GetErrorMessage());

                response = null;
                return false;
            }
        }

        protected void SetCadValues(
            string commandName,
            object commandParameters,
            Func<string, JObject, CommandResponse> sendCommand)
        {
            TryGetCadResponse(
                commandName,
                JObject.FromObject(commandParameters),
                sendCommand,
                out var result);
        }

        // Same as SetCadValues, but hands the per-item results of the command
        // out through the ErrorMessages output added by OutErrorMessages.
        protected void SetCadValuesWithErrorMessages(
            string commandName,
            object commandParameters,
            Func<string, JObject, CommandResponse> sendCommand,
            IGH_DataAccess da,
            int outputIndex = 0)
        {
            if (!TryGetCadResponse(
                    commandName,
                    commandParameters == null
                        ? new JObject()
                        : JObject.FromObject(commandParameters),
                    sendCommand,
                    out var response))
            {
                return;
            }

            da.SetDataList(
                outputIndex,
                ExecutionResultsResponse.ErrorMessages(response));
        }

        // A dry run changes nothing, so the items it refuses are reported as
        // warnings, not as errors.
        protected void AddDryRunWarnings(
            IEnumerable<string> errorMessages)
        {
            foreach (var message in errorMessages)
            {
                if (!string.IsNullOrEmpty(message))
                {
                    AddRuntimeMessage(
                        GH_RuntimeMessageLevel.Warning,
                        message);
                }
            }
        }

        // The creator commands answer with one item per requested item, holding
        // either the identifier of the created item or an error. Hands the
        // identifiers out through one output and the error messages through
        // another, so a failed item does not shift the identifiers of the
        // others.
        protected void SetCreatedIdsAndErrorMessages<T>(
            IGH_DataAccess da,
            JObject response,
            string arrayKey,
            string idKey,
            int idsOutputIndex = 0,
            int errorsOutputIndex = 1)
            where T : class
        {
            var ids = new List<T>();
            var errorMessages = new List<string>();

            if (response?[arrayKey] is JArray items)
            {
                foreach (var item in items)
                {
                    var error = item?["error"];
                    if (error != null)
                    {
                        ids.Add(null);
                        errorMessages.Add(
                            error["message"]?.ToString() ?? "Unknown error.");
                        continue;
                    }

                    ids.Add(item?[idKey]?.ToObject<T>());
                    errorMessages.Add("");
                }
            }

            da.SetDataList(
                idsOutputIndex,
                ids);

            da.SetDataList(
                errorsOutputIndex,
                errorMessages);
        }

        // Same as SetCadValues, but hands the created identifiers and the
        // per-item error messages out through the first two outputs.
        protected void SetCadValuesWithCreatedIds<T>(
            string commandName,
            object commandParameters,
            Func<string, JObject, CommandResponse> sendCommand,
            IGH_DataAccess da,
            string arrayKey,
            string idKey)
            where T : class
        {
            if (!TryGetCadResponse(
                    commandName,
                    commandParameters == null
                        ? new JObject()
                        : JObject.FromObject(commandParameters),
                    sendCommand,
                    out var response))
            {
                return;
            }

            SetCreatedIdsAndErrorMessages<T>(
                da,
                response,
                arrayKey,
                idKey);
        }

        protected bool TryGetConvertedCadValues<T>(
            string commandName,
            object commandParametersObject,
            Func<string, JObject, CommandResponse> sendCommand,
            Func<JObject, T> deserializer,
            out T response)
            where T : class
        {
            response = null;

            var commandParameters = commandParametersObject == null
                ? new JObject()
                : JObject.FromObject(commandParametersObject);

            if (!TryGetCadResponse(
                    commandName,
                    commandParameters,
                    sendCommand,
                    out var cadResponse))
            {
                return false;
            }

            try
            {
                response = deserializer.Invoke(cadResponse);
                if (response is ExecutionResultResponse)
                {
                    var result = response as ExecutionResultResponse;
                    if (!result.ExecutionResult.Success)
                    {
                        this.AddError(
                            $"Failed execution: {result.ExecutionResult.Message()}");
                    }
                }
                else if (response is ExecutionResultsResponse)
                {
                    var results = response as ExecutionResultsResponse;
                    if (results.ExecutionResults.All(x => !x.Success))
                    {
                        this.AddError(
                            $"Failed executions, the first error message: {results.ExecutionResults.First().Message()}");
                    }
                }
                return true;
            }
            catch (Exception ex)
            {
                this.AddError(
                    $"Failed to deserialize JSON response to {typeof(T).Name}: {ex.Message}");
            }

            return false;
        }
    }

    public abstract class ArchicadAccessorComponent
        : Component, IButtonComponent
    {
        public abstract string CommandName { get; }

        public ArchicadAccessorComponent(
            string name,
            string description,
            string subCategory)
            : base(
                name,
                description,
                subCategory)
        {
            CapsuleButtonTexts = new List<string> { "Refresh" };
        }

        protected override void AppendAdditionalComponentMenuItems(
            ToolStripDropDown menu)
        {
            base.AppendAdditionalComponentMenuItems(menu);
            Menu_AppendItem(
                menu,
                "Refresh from Archicad",
                OnRefreshButtonClicked);
        }

        public override void CreateAttributes()
        {
            m_attributes = new ButtonAttributes(this);
        }

        public virtual void OnCapsuleButtonPressed(
            int buttonIndex)
        {
            ManualRefresh();
        }

        private void OnRefreshButtonClicked(
            object sender,
            EventArgs e)
        {
            ManualRefresh();
        }

        public void ManualRefresh()
        {
            ManualRefreshRequested = true;
            try
            {
                ExpireSolution(true);
            }
            finally
            {
                ManualRefreshRequested = false;
            }
        }

        protected override void ExpireDownStreamObjects()
        {
            base.ExpireDownStreamObjects();

            foreach (var input in Params.Input)
            {
                if (input is ArchicadAccessorValueList valueList)
                {
                    valueList.RefreshItems();
                }
            }
        }

        protected override void SolveInstance(
            IGH_DataAccess da)
        {
            if (!AutoRefresh && !ManualRefreshRequested)
            {
                AddRuntimeMessage(
                    GH_RuntimeMessageLevel.Remark,
                    "Outdated, waiting for manual refresh");
                return;
            }

            Solve(da);
        }

        public List<string> CapsuleButtonTexts { get; set; }

        protected abstract void Solve(
            IGH_DataAccess da);
    }

    public abstract class ArchicadExecutorComponent
        : Component, IButtonComponent
    {
        public abstract string CommandName { get; }

        public ArchicadExecutorComponent(
            string name,
            string description,
            string subCategory)
            : base(
                name,
                description,
                subCategory)
        {
            CapsuleButtonTexts = new List<string> { "Execute" };
        }

        protected override void AppendAdditionalComponentMenuItems(
            ToolStripDropDown menu)
        {
            base.AppendAdditionalComponentMenuItems(menu);
            Menu_AppendItem(
                menu,
                "Execute in Archicad",
                OnExecuteButtonClicked);
        }

        public override void CreateAttributes()
        {
            m_attributes = new ButtonAttributes(this);
        }

        public virtual void OnCapsuleButtonPressed(
            int buttonIndex)
        {
            ManualExecute();
        }

        private void OnExecuteButtonClicked(
            object sender,
            EventArgs e)
        {
            ManualExecute();
        }

        public void ManualExecute()
        {
            ManualExecuteRequested = true;
            try
            {
                ExpireSolution(true);
            }
            finally
            {
                ManualExecuteRequested = false;
            }
        }

        protected override void ExpireDownStreamObjects()
        {
            base.ExpireDownStreamObjects();

            foreach (var input in Params.Input)
            {
                if (input is ArchicadAccessorValueList valueList)
                {
                    valueList.RefreshItems();
                }
            }
        }

        protected override void SolveInstance(
            IGH_DataAccess DA)
        {
            if (!AutoExecute && !ManualExecuteRequested)
            {
                AddRuntimeMessage(
                    GH_RuntimeMessageLevel.Remark,
                    "Waiting for manual execution");
                return;
            }

            Solve(DA);
        }

        protected abstract void Solve(
            IGH_DataAccess da);

        public List<string> CapsuleButtonTexts { get; set; }
    }

    public abstract class ButtonComponent : Component, IButtonComponent
    {
        private int _additionalWidth;

        public ButtonComponent(
            string name,
            string description,
            string subCategory,
            string buttonText,
            int additionalWidth = 0)
            : base(
                name,
                description,
                subCategory)
        {
            CapsuleButtonTexts = new List<string> { buttonText };
            _additionalWidth = additionalWidth;
            CreateAttributes();
        }

        public override void CreateAttributes()
        {
            this.m_attributes = new ButtonAttributes(this, 1, _additionalWidth);
        }

        public abstract void OnCapsuleButtonPressed(
            int buttonIndex);

        public List<string> CapsuleButtonTexts { get; set; }
    }
}