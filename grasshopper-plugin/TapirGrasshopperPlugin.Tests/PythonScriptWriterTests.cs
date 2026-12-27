using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ArchiCad;
using Xunit;

namespace TapirGrasshopperPlugin.Tests
{
    public class PythonScriptWriterTests
    {
        private const string WallA = "11111111-2222-3333-4444-555555555555";
        private const string WallB = "AAAAAAAA-BBBB-CCCC-DDDD-EEEEEEEEEEEE";

        private static CommandResponse Answer(
            string json)
        {
            return new CommandResponse
            {
                Succeeded = true,
                Result = JObject.Parse(json)
            };
        }

        private static List<ScriptStep> Record(
            params (string component, CommandLog log, bool tapir, string name, string parameters, CommandResponse answer)[] commands)
        {
            foreach (var c in commands)
            {
                c.log.Add(
                    c.tapir,
                    c.name,
                    c.parameters == null ? null : JObject.Parse(c.parameters),
                    c.answer);
            }

            return commands
                .Select(c => (c.component, c.log))
                .Distinct()
                .SelectMany(x => x.log.Commands.Select(command => new ScriptStep(x.component, command)))
                .ToList();
        }

        [Fact]
        public void GuidsOfAnEarlierAnswerAreTakenFromIt()
        {
            var create = new CommandLog();
            var modify = new CommandLog();
            var steps = Record(
                ("Walls", create, true, "CreateWalls",
                    "{\"wallsData\": [{\"begCoordinate\": {\"x\": 0, \"y\": 0}, \"endCoordinate\": {\"x\": 5.5, \"y\": 0}}]}",
                    Answer("{\"elements\": [{\"elementId\": {\"guid\": \"" + WallA + "\"}}]}")),
                // Sent in lower case, as Grasshopper may: still the same wall.
                ("Set height", modify, true, "SetDetailsOfElements",
                    "{\"elementsWithDetails\": [{\"elementId\": {\"guid\": \"" + WallA.ToLowerInvariant() + "\"}, \"details\": {\"height\": 3}}]}",
                    Answer("{\"executionResults\": [{\"success\": true}]}")));

            var script = PythonScriptWriter.Write(steps, "Make a wall", "walls.gh");

            Assert.Contains("r1 = tapir(\"CreateWalls\"", script);
            Assert.Contains("\"elementId\": r1[\"elements\"][0][\"elementId\"]", script);
            Assert.DoesNotContain(WallA, script, StringComparison.OrdinalIgnoreCase);
            Assert.Contains("\"x\": 5.5", script);
            Assert.Contains("# changes = \"model\"", script);
            Assert.Contains("Make a wall", script);
            Assert.Contains("walls.gh", script);
            // Step 2's answer is used by nothing, so it gets no variable.
            Assert.DoesNotContain("r2 =", script);
        }

        [Fact]
        public void AWholeListOfAnAnswerIsTakenWhole()
        {
            var select = new CommandLog();
            var highlight = new CommandLog();
            var steps = Record(
                ("GetSelectedElements", select, true, "GetSelectedElements", null,
                    Answer("{\"elements\": [{\"elementId\": {\"guid\": \"" + WallA + "\"}}, {\"elementId\": {\"guid\": \"" + WallB + "\"}}]}")),
                ("GetDetailsOfElements", highlight, true, "GetDetailsOfElements",
                    "{\"elements\": [{\"elementId\": {\"guid\": \"" + WallA + "\"}}, {\"elementId\": {\"guid\": \"" + WallB + "\"}}]}",
                    Answer("{\"detailsOfElements\": []}")));

            var script = PythonScriptWriter.Write(steps, null, null);

            Assert.Contains("r1 = tapir(\"GetSelectedElements\")", script);
            Assert.Contains("tapir(\"GetDetailsOfElements\", {\"elements\": r1[\"elements\"]})", script);
            Assert.Contains("# changes = \"read-only\"", script);
        }

        [Fact]
        public void StepsFollowTheOrderTheyWereSent()
        {
            var first = new CommandLog();
            var second = new CommandLog();
            second.Add(true, "GetSelectedElements", null, Answer("{\"elements\": []}"));
            first.Add(false, "GetProductInfo", null, Answer("{\"version\": 29}"));

            var steps = first.Commands.Select(c => new ScriptStep("Info", c))
                .Concat(second.Commands.Select(c => new ScriptStep("Selection", c)));
            var script = PythonScriptWriter.Write(steps, "Order", null);

            Assert.True(
                script.IndexOf("GetSelectedElements", StringComparison.Ordinal) <
                script.IndexOf("archicad(\"GetProductInfo\")", StringComparison.Ordinal));
        }

        [Fact]
        public void ALaterSolutionThatSendsReplacesTheCommands()
        {
            var log = new CommandLog();
            log.StartSolution();
            log.Add(true, "CreateWalls", new JObject(), Answer("{}"));

            // A solution that sends nothing (waiting for Execute) keeps them.
            log.StartSolution();
            Assert.Single(log.Commands);
            Assert.Equal("CreateWalls", log.Commands[0].Name);

            log.StartSolution();
            log.Add(true, "GetDetailsOfElements", new JObject(), Answer("{}"));
            log.Add(true, "GetDetailsOfElements", new JObject(), Answer("{}"));
            Assert.Equal(2, log.Commands.Count);
            Assert.All(log.Commands, c => Assert.Equal("GetDetailsOfElements", c.Name));
        }

        [Fact]
        public void TheRecordIsACopy()
        {
            var log = new CommandLog();
            var parameters = JObject.Parse("{\"height\": 3}");
            log.Add(true, "ModifyWalls", parameters, Answer("{}"));
            parameters["height"] = 4;

            Assert.Equal(3, (int)log.Commands[0].Parameters["height"]);
        }

        [Fact]
        public void AFailedCommandIsCommentedOut()
        {
            var log = new CommandLog();
            log.Add(true, "CreateWalls", JObject.Parse("{\"wallsData\": []}"), new CommandResponse
            {
                Succeeded = false,
                Error = new CommandError { Code = 100, Message = "Failed to connect to Archicad." }
            });
            log.Add(true, "CreateSlabs", JObject.Parse("{\"slabsData\": []}"),
                Answer("{\"error\": {\"code\": 1, \"message\": \"Needs Archicad 29.\"}}"));

            var script = PythonScriptWriter.Write(
                log.Commands.Select(c => new ScriptStep("Walls", c)), "Failed", null);

            Assert.Contains("# It failed in Grasshopper (Failed to connect to Archicad.)", script);
            Assert.Contains("# tapir(\"CreateWalls\", {\"wallsData\": []})", script);
            Assert.Contains("# It failed in Grasshopper (Needs Archicad 29.)", script);
            Assert.Contains("print(\"0 commands sent.\")", script);
        }

        [Fact]
        public void ValuesArePythonLiterals()
        {
            var log = new CommandLog();
            log.Add(true, "SetSomething", JObject.Parse(
                "{\"on\": true, \"off\": false, \"none\": null, \"whole\": 3.0, \"small\": 1e-7, " +
                "\"text\": \"a \\\"quoted\\\" \\\\ name\\nnext\", \"accent\": \"Façade\"}"), Answer("{}"));

            var script = PythonScriptWriter.Write(
                log.Commands.Select(c => new ScriptStep("Set", c)), "Literals", null);

            Assert.Contains("\"on\": True", script);
            Assert.Contains("\"off\": False", script);
            Assert.Contains("\"none\": None", script);
            Assert.Contains("\"whole\": 3.0", script);
            Assert.Contains("\"small\": 1E-07", script);
            Assert.Contains("\"text\": \"a \\\"quoted\\\" \\\\ name\\nnext\"", script);
            Assert.Contains("\"accent\": \"Façade\"", script);
        }

        [Fact]
        public void LongValuesAreSplitIntoLines()
        {
            var log = new CommandLog();
            var points = new JArray(Enumerable.Range(0, 20).Select(i => JObject.FromObject(new { x = i, y = i * 2 })));
            log.Add(true, "CreatePolylines", new JObject { ["points"] = points }, Answer("{}"));

            var script = PythonScriptWriter.Write(
                log.Commands.Select(c => new ScriptStep("Lines", c)), "Long", null);

            Assert.Contains("tapir(\"CreatePolylines\", {\n    \"points\": [\n        {\"x\": 0, \"y\": 0},\n", script);
            Assert.All(script.Split('\n'), line => Assert.True(line.Length <= 100, line));
        }

        [Fact]
        public void NoCommandsSaysSo()
        {
            var script = PythonScriptWriter.Write(new List<ScriptStep>(), "Empty", null);

            Assert.Contains("sent no commands", script);
        }

        // Writes a sample script for a check with Python, when asked:
        // TAPIR_SAMPLE_SCRIPT=<file> dotnet test
        [Fact]
        public void WritesASampleWhenAsked()
        {
            var path = Environment.GetEnvironmentVariable("TAPIR_SAMPLE_SCRIPT");
            if (string.IsNullOrEmpty(path))
            {
                return;
            }

            var create = new CommandLog();
            var modify = new CommandLog();
            var info = new CommandLog();
            var failed = new CommandLog();
            var height = new CommandLog();
            var steps = Record(
                ("Version", info, false, "GetProductInfo", null, Answer("{\"version\": 29, \"buildNumber\": 3000, \"languageCode\": \"INT\"}")),
                ("Walls", create, true, "CreateWalls",
                    "{\"wallsData\": [{\"begCoordinate\": {\"x\": 0, \"y\": 0}, \"endCoordinate\": {\"x\": 5.5, \"y\": 0}}, " +
                    "{\"begCoordinate\": {\"x\": 5.5, \"y\": 0}, \"endCoordinate\": {\"x\": 5.5, \"y\": 4}}]}",
                    Answer("{\"elements\": [{\"elementId\": {\"guid\": \"" + WallA + "\"}}, {\"elementId\": {\"guid\": \"" + WallB + "\"}}]}")),
                ("Details", modify, true, "GetDetailsOfElements",
                    "{\"elements\": [{\"elementId\": {\"guid\": \"" + WallA + "\"}}, {\"elementId\": {\"guid\": \"" + WallB + "\"}}]}",
                    Answer("{\"detailsOfElements\": []}")),
                ("Height", height, true, "SetDetailsOfElements",
                    "{\"elementsWithDetails\": [{\"elementId\": {\"guid\": \"" + WallB + "\"}, \"details\": {\"height\": 3.2}}]}",
                    Answer("{\"executionResults\": [{\"success\": true}]}")),
                ("Slabs", failed, true, "CreateSlabs", "{\"slabsData\": []}",
                    new CommandResponse { Succeeded = false, Error = new CommandError { Code = 100, Message = "Failed to connect to Archicad." } }));

            File.WriteAllText(path, PythonScriptWriter.Write(steps, "Sample \"export\"", "Sample.gh"));
        }
    }
}
