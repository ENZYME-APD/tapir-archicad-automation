using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Linq;

namespace TapirGrasshopperPlugin.Helps
{
    // Finds where the value of a slider, toggle, value list or panel wired
    // into a component went in the parameters the component sent, so the
    // exported script can put the value of its input there instead.
    //
    // A component builds its parameters in code of its own, so the value is
    // looked for: under a key named like the component's input (the
    // components built from a command's schema name their inputs after its
    // keys), else anywhere, when the value is distinctive enough (not a
    // true/false or a 0, 1 or -1, which say nothing about where they came
    // from). A value the component changed (a unit converted, a sum) is not
    // found, and stays as it was.
    public static class ScriptInputMatcher
    {
        public static List<string> FindPaths(
            JToken parameters,
            JToken value,
            IEnumerable<string> inputNames)
        {
            if (parameters == null || value == null)
            {
                return new List<string>();
            }

            var names = new HashSet<string>(
                inputNames.Where(x => x != null).Select(Normalize));
            var matches = Leaves(parameters)
                .Where(x => SameValue(x.Value, value))
                .ToList();

            var named = matches.Where(x => names.Contains(Normalize(x.Key))).ToList();
            if (named.Count > 0)
            {
                return named.Select(x => x.Value.Path).ToList();
            }

            return Distinctive(value)
                ? matches.Select(x => x.Value.Path).ToList()
                : new List<string>();
        }

        private static string Normalize(
            string name)
        {
            return new string((name ?? "").Where(char.IsLetterOrDigit).ToArray())
                .ToLowerInvariant();
        }

        private static IEnumerable<KeyValuePair<string, JValue>> Leaves(
            JToken token,
            string key = null)
        {
            switch (token)
            {
                case JObject obj:
                    return obj.Properties().SelectMany(p => Leaves(p.Value, p.Name));
                case JArray array:
                    return array.SelectMany(x => Leaves(x, key));
                case JValue value:
                    return new[] { new KeyValuePair<string, JValue>(key, value) };
                default:
                    return Enumerable.Empty<KeyValuePair<string, JValue>>();
            }
        }

        private static bool IsNumber(
            JToken value)
        {
            return value.Type == JTokenType.Integer || value.Type == JTokenType.Float;
        }

        private static bool SameValue(
            JValue sent,
            JToken value)
        {
            if (IsNumber(sent) && IsNumber(value))
            {
                var a = (double)sent;
                var b = (double)value;
                return Math.Abs(a - b) <= 1e-9 * Math.Max(1.0, Math.Abs(b));
            }

            if (sent.Type == JTokenType.Boolean && value.Type == JTokenType.Boolean)
            {
                return (bool)sent == (bool)value;
            }

            if (sent.Type == JTokenType.String && value.Type == JTokenType.String)
            {
                return string.Equals((string)sent, (string)value, StringComparison.Ordinal);
            }

            return false;
        }

        private static bool Distinctive(
            JToken value)
        {
            switch (value.Type)
            {
                case JTokenType.String:
                    return ((string)value).Length > 0;
                case JTokenType.Integer:
                case JTokenType.Float:
                {
                    var number = (double)value;
                    return !(number == Math.Round(number) && Math.Abs(number) <= 1);
                }
                default:
                    return false;
            }
        }
    }
}
