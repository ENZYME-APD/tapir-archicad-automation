using Grasshopper.Kernel;
using Grasshopper.Kernel.Parameters;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using Rhino.Geometry;
using System;
using System.Collections.Generic;
using System.Reflection;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.Generic;

namespace TapirGrasshopperPlugin.Components
{
    // What a schema-built input or output carries.
    public enum SchemaKind
    {
        Text,
        Number,
        Integer,
        Boolean,
        Point2D,      // {"x", "y"}, a Grasshopper point (z is left out)
        Point3D,      // {"x", "y", "z"}
        Guid,         // {"guid"}: an element, attribute or other identifier
        Json,         // any other value, as JSON text
        ErrorMessages, // the executionResults of the response, one message per item
        Error         // the message of an {"error": {...}}, of the response or of each item
    }

    // One input or output of a component built from its command's schemas:
    // the JSON key, the Grasshopper name and how the value is converted.
    public class SchemaParameter
    {
        public string Key;
        public string Name;
        public string Description;
        public SchemaKind Kind;
        public bool Optional;

        // Inputs: a field of each item of the command's batch array (one value per item).
        // Outputs: a field of each item of the response array ArrayKey.
        public bool PerItem;
        public string ArrayKey;

        // A top-level array of values (a list input or output).
        public bool IsList;

        // A top-level input or output.
        public static SchemaParameter Value(
            string key,
            string name,
            SchemaKind kind,
            string description,
            bool optional = false,
            bool list = false)
        {
            return new SchemaParameter
            {
                Key = key,
                Name = name,
                Kind = kind,
                Description = description,
                Optional = optional,
                IsList = list
            };
        }

        // An input: the field of each item of the batch array.
        public static SchemaParameter Field(
            string key,
            string name,
            SchemaKind kind,
            string description,
            bool optional = false)
        {
            return new SchemaParameter
            {
                Key = key,
                Name = name,
                Kind = kind,
                Description = description,
                Optional = optional,
                PerItem = true
            };
        }

        // An output: the field of each item of the response array arrayKey.
        public static SchemaParameter ItemField(
            string arrayKey,
            string key,
            string name,
            SchemaKind kind,
            string description)
        {
            return new SchemaParameter
            {
                ArrayKey = arrayKey,
                Key = key,
                Name = name,
                Kind = kind,
                Description = description,
                PerItem = true
            };
        }
    }

    // Builds a component from its command's schemas (written by
    // tools/new_gh_component.py): it adds the inputs and outputs, turns the
    // inputs into the command's parameters and the response into the
    // outputs. A command whose input has one array of objects (its batch,
    // e.g. "doors" of RecreateDoors) gets one list input per field of those
    // objects; each holds one value per item, or one for all of them, and an
    // optional one may be left empty, so the field is left out.
    public class SchemaCommand
    {
        private readonly string _batchKey;
        private readonly SchemaParameter[] _inputs;
        private readonly SchemaParameter[] _outputs;

        public SchemaCommand(
            string batchKey,
            SchemaParameter[] inputs,
            SchemaParameter[] outputs)
        {
            _batchKey = batchKey;
            _inputs = inputs ?? new SchemaParameter[0];
            _outputs = outputs ?? new SchemaParameter[0];
        }

        // Turns a Guid list input ([{"guid"}, ...]) into the array of
        // identifier objects a command takes ([{idKey: {"guid"}}, ...]),
        // e.g. "elements" with "elementId" or "databases" with "databaseId".
        public static void WrapIds(
            JObject parameters,
            string key,
            string idKey)
        {
            if (!(parameters[key] is JArray ids))
            {
                return;
            }

            var wrapped = new JArray();
            foreach (var id in ids)
            {
                wrapped.Add(new JObject { [idKey] = id.DeepClone() });
            }
            parameters[key] = wrapped;
        }

        public void AddInputs(
            Component component)
        {
            foreach (var p in _inputs)
            {
                var list = p.PerItem || p.IsList;
                component.AddInputParameter(
                    CreateParam(
                        p.Kind,
                        true),
                    p.Name,
                    p.Description.WithTypeName(TypeName(p.Kind, list, true)),
                    list ? GH_ParamAccess.list : GH_ParamAccess.item,
                    p.Optional);
            }
        }

        public void AddOutputs(
            Component component)
        {
            foreach (var p in _outputs)
            {
                var list = p.PerItem || p.IsList ||
                           p.Kind == SchemaKind.ErrorMessages;
                component.AddOutputParameter(
                    CreateParam(
                        p.Kind,
                        false),
                    p.Name,
                    p.Description.WithTypeName(TypeName(p.Kind, list, false)),
                    list ? GH_ParamAccess.list : GH_ParamAccess.item);
            }
        }

        // send gives the response of the command, or null when it failed
        // (the component then already shows the error).
        public void Solve(
            Component component,
            IGH_DataAccess da,
            Func<JObject, JObject> send)
        {
            if (!TryBuildParameters(
                    component,
                    da,
                    out var parameters))
            {
                return;
            }

            var response = send(parameters);
            if (response == null)
            {
                return;
            }

            SetOutputs(
                da,
                response);
        }

        private bool TryBuildParameters(
            Component component,
            IGH_DataAccess da,
            out JObject parameters)
        {
            parameters = new JObject();
            var columns = new List<KeyValuePair<SchemaParameter, List<JToken>>>();
            var count = 0;

            for (var i = 0; i < _inputs.Length; i++)
            {
                var p = _inputs[i];
                if (p.PerItem || p.IsList)
                {
                    var values = ReadList(
                        da,
                        i,
                        p.Kind);
                    if (values.Contains(null))
                    {
                        component.AddError($"The {p.Name} input has a value that is not {Expected(p.Kind)}.");
                        return false;
                    }

                    if (p.IsList)
                    {
                        if (values.Count > 0 || !p.Optional)
                        {
                            parameters[p.Key] = new JArray(values);
                        }
                        continue;
                    }

                    columns.Add(new KeyValuePair<SchemaParameter, List<JToken>>(p, values));
                    count = Math.Max(count, values.Count);
                    continue;
                }

                if (!TryReadItem(
                        da,
                        i,
                        p.Kind,
                        out var value))
                {
                    continue;
                }

                if (value == null)
                {
                    component.AddError($"The {p.Name} input is not {Expected(p.Kind)}.");
                    return false;
                }

                parameters[p.Key] = value;
            }

            if (_batchKey == null)
            {
                return true;
            }

            foreach (var column in columns)
            {
                var n = column.Value.Count;
                if (n > 1 && n != count)
                {
                    component.AddError(
                        $"The count of {column.Key.Name} must be 1 or {count}, the count of the longest list input.");
                    return false;
                }
            }

            var items = new JArray();
            for (var k = 0; k < count; k++)
            {
                var item = new JObject();
                foreach (var column in columns)
                {
                    var values = column.Value;
                    if (values.Count > 0)
                    {
                        item[column.Key.Key] = values[values.Count == 1 ? 0 : k].DeepClone();
                    }
                }
                items.Add(item);
            }

            parameters[_batchKey] = items;
            return true;
        }

        private void SetOutputs(
            IGH_DataAccess da,
            JObject response)
        {
            for (var i = 0; i < _outputs.Length; i++)
            {
                var p = _outputs[i];
                if (p.Kind == SchemaKind.ErrorMessages)
                {
                    da.SetDataList(
                        i,
                        ExecutionResultsResponse.ErrorMessages(
                            response,
                            p.Key));
                }
                else if (p.PerItem)
                {
                    var values = new List<object>();
                    if (response[p.ArrayKey] is JArray array)
                    {
                        foreach (var item in array)
                        {
                            values.Add(
                                p.Kind == SchemaKind.Error
                                    ? JsonOutputHelp.ErrorMessage(item)
                                    : ToValue(
                                        item is JObject ? item[p.Key] : null,
                                        p.Kind));
                        }
                    }
                    da.SetDataList(
                        i,
                        values);
                }
                else if (p.IsList)
                {
                    var values = new List<object>();
                    if (response[p.Key] is JArray array)
                    {
                        foreach (var item in array)
                        {
                            values.Add(
                                ToValue(
                                    item,
                                    p.Kind));
                        }
                    }
                    da.SetDataList(
                        i,
                        values);
                }
                else
                {
                    da.SetData(
                        i,
                        p.Kind == SchemaKind.Error
                            ? response[p.Key]?["message"]?.ToString()
                            : ToValue(
                                response[p.Key],
                                p.Kind));
                }
            }
        }

        // ---------------------------------------------------------- inputs --

        // The values of a list input; null for a value of the wrong kind.
        internal static List<JToken> ReadList(
            IGH_DataAccess da,
            int index,
            SchemaKind kind)
        {
            var result = new List<JToken>();
            switch (kind)
            {
                case SchemaKind.Number:
                {
                    var values = new List<double>();
                    da.GetDataList(index, values);
                    foreach (var v in values)
                    {
                        result.Add(new JValue(v));
                    }
                    break;
                }
                case SchemaKind.Integer:
                {
                    var values = new List<int>();
                    da.GetDataList(index, values);
                    foreach (var v in values)
                    {
                        result.Add(new JValue(v));
                    }
                    break;
                }
                case SchemaKind.Boolean:
                {
                    var values = new List<bool>();
                    da.GetDataList(index, values);
                    foreach (var v in values)
                    {
                        result.Add(new JValue(v));
                    }
                    break;
                }
                case SchemaKind.Point2D:
                case SchemaKind.Point3D:
                {
                    var values = new List<Point3d>();
                    da.GetDataList(index, values);
                    foreach (var v in values)
                    {
                        result.Add(FromPoint(v, kind));
                    }
                    break;
                }
                case SchemaKind.Guid:
                {
                    var values = new List<GH_ObjectWrapper>();
                    da.GetDataList(index, values);
                    foreach (var v in values)
                    {
                        result.Add(FromGuid(v));
                    }
                    break;
                }
                default:
                {
                    var values = new List<string>();
                    da.GetDataList(index, values);
                    foreach (var v in values)
                    {
                        result.Add(FromText(v, kind));
                    }
                    break;
                }
            }
            return result;
        }

        // False when the input has no value; value is null when it has one of the wrong kind.
        private static bool TryReadItem(
            IGH_DataAccess da,
            int index,
            SchemaKind kind,
            out JToken value)
        {
            value = null;
            switch (kind)
            {
                case SchemaKind.Number:
                {
                    var v = 0.0;
                    if (!da.GetData(index, ref v))
                    {
                        return false;
                    }
                    value = new JValue(v);
                    return true;
                }
                case SchemaKind.Integer:
                {
                    var v = 0;
                    if (!da.GetData(index, ref v))
                    {
                        return false;
                    }
                    value = new JValue(v);
                    return true;
                }
                case SchemaKind.Boolean:
                {
                    var v = false;
                    if (!da.GetData(index, ref v))
                    {
                        return false;
                    }
                    value = new JValue(v);
                    return true;
                }
                case SchemaKind.Point2D:
                case SchemaKind.Point3D:
                {
                    var v = Point3d.Unset;
                    if (!da.GetData(index, ref v))
                    {
                        return false;
                    }
                    value = FromPoint(v, kind);
                    return true;
                }
                case SchemaKind.Guid:
                {
                    GH_ObjectWrapper v = null;
                    if (!da.GetData(index, ref v))
                    {
                        return false;
                    }
                    value = FromGuid(v);
                    return true;
                }
                default:
                {
                    string v = null;
                    if (!da.GetData(index, ref v))
                    {
                        return false;
                    }
                    value = FromText(v, kind);
                    return true;
                }
            }
        }

        private static JToken FromPoint(
            Point3d point,
            SchemaKind kind)
        {
            if (!point.IsValid)
            {
                return null;
            }
            var result = new JObject
            {
                ["x"] = point.X,
                ["y"] = point.Y
            };
            if (kind == SchemaKind.Point3D)
            {
                result["z"] = point.Z;
            }
            return result;
        }

        private static JToken FromText(
            string text,
            SchemaKind kind)
        {
            if (kind != SchemaKind.Json)
            {
                return new JValue(text ?? "");
            }
            if (string.IsNullOrWhiteSpace(text))
            {
                return null;
            }
            try
            {
                return JToken.Parse(text);
            }
            catch (JsonException)
            {
                return null;
            }
        }

        // {"guid": ...} of a text, a Guid or a Tapir identifier object
        // (ElementGuidWrapper, AttributeGuidObject, ...); null when there is none.
        private static JToken FromGuid(
            object value)
        {
            var text = GuidText(value);
            if (text == null || !Guid.TryParse(text, out var guid))
            {
                return null;
            }
            return new JObject { ["guid"] = guid.ToString() };
        }

        private static string GuidText(
            object value)
        {
            for (var depth = 0; value != null && depth < 4; depth++)
            {
                if (value is GH_ObjectWrapper wrapper)
                {
                    value = wrapper.Value;
                    continue;
                }
                if (value is GH_String ghString)
                {
                    return ghString.Value;
                }
                if (value is GH_Guid ghGuid)
                {
                    return ghGuid.Value.ToString();
                }
                if (value is string || value is Guid)
                {
                    return value.ToString();
                }

                try
                {
                    var type = value.GetType();
                    var field = type.GetField("Guid");
                    if (field != null)
                    {
                        return field.GetValue(value)?.ToString();
                    }
                    var property = type.GetProperty("Guid") ?? type.GetProperty("Id");
                    if (property == null)
                    {
                        return null;
                    }
                    value = property.GetValue(value, null);
                }
                catch (AmbiguousMatchException)
                {
                    return null;
                }
            }
            return null;
        }

        // --------------------------------------------------------- outputs --

        internal static object ToValue(
            JToken token,
            SchemaKind kind)
        {
            if (token == null || token.Type == JTokenType.Null)
            {
                return null;
            }
            try
            {
                switch (kind)
                {
                    case SchemaKind.Number:
                        return (double?)token;
                    case SchemaKind.Integer:
                        return (int?)token;
                    case SchemaKind.Boolean:
                        return (bool?)token;
                    case SchemaKind.Point2D:
                    case SchemaKind.Point3D:
                        return JsonOutputHelp.Point(token);
                    case SchemaKind.Guid:
                        return token is JObject ? token["guid"]?.ToString() : token.ToString();
                    case SchemaKind.Json:
                        return token.ToString(Formatting.Indented);
                    default:
                        return token.Type == JTokenType.String
                            ? (string)token
                            : token.ToString(Formatting.None);
                }
            }
            catch (Exception e) when (e is ArgumentException || e is FormatException || e is InvalidCastException || e is OverflowException)
            {
                return null;
            }
        }

        // ---------------------------------------------------------- params --

        internal static IGH_Param CreateParam(
            SchemaKind kind,
            bool input)
        {
            switch (kind)
            {
                case SchemaKind.Number:
                    return new Param_Number();
                case SchemaKind.Integer:
                    return new Param_Integer();
                case SchemaKind.Boolean:
                    return new Param_Boolean();
                case SchemaKind.Point2D:
                case SchemaKind.Point3D:
                    return new Param_Point();
                case SchemaKind.Guid:
                    return input ? (IGH_Param)new Param_GenericObject() : new Param_String();
                default:
                    return new Param_String();
            }
        }

        internal static string TypeName(
            SchemaKind kind,
            bool list,
            bool input)
        {
            string name;
            switch (kind)
            {
                case SchemaKind.Number:
                    name = "number";
                    break;
                case SchemaKind.Integer:
                    name = "integer";
                    break;
                case SchemaKind.Boolean:
                    name = "boolean";
                    break;
                case SchemaKind.Point2D:
                case SchemaKind.Point3D:
                    name = "point";
                    break;
                case SchemaKind.Guid:
                    name = input ? "generic" : "text";
                    break;
                default:
                    name = "text";
                    break;
            }
            return name + (list ? "List" : "Item");
        }

        internal static string Expected(
            SchemaKind kind)
        {
            switch (kind)
            {
                case SchemaKind.Point2D:
                case SchemaKind.Point3D:
                    return "a valid point";
                case SchemaKind.Guid:
                    return "an identifier (a Guid)";
                case SchemaKind.Json:
                    return "valid JSON";
                default:
                    return "valid";
            }
        }
    }
}
