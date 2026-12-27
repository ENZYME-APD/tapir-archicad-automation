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
    public class ScriptInputsTests
    {
        private static CommandResponse Answer(
            string json)
        {
            return new CommandResponse { Succeeded = true, Result = JObject.Parse(json) };
        }

        private static RecordedCommand Send(
            CommandLog log,
            string name,
            string parameters,
            string answer = "{}")
        {
            log.Add(true, name, parameters == null ? null : JObject.Parse(parameters), Answer(answer));
            return log.Commands.Last();
        }

        [Fact]
        public void AValueIsFoundUnderTheKeyOfItsInput()
        {
            var parameters = JObject.Parse(
                "{\"walls\": [{\"height\": 3, \"thickness\": 3}, {\"height\": 3, \"thickness\": 0.3}]}");

            var paths = ScriptInputMatcher.FindPaths(parameters, new JValue(3), new[] { "Height" });

            Assert.Equal(new[] { "walls[0].height", "walls[1].height" }, paths);
        }

        [Fact]
        public void ADistinctiveValueIsFoundAnywhere()
        {
            var parameters = JObject.Parse("{\"wallsData\": [{\"begCoordinate\": {\"x\": 2.75, \"y\": 0}}]}");

            Assert.Equal(
                new[] { "wallsData[0].begCoordinate.x" },
                ScriptInputMatcher.FindPaths(parameters, new JValue(2.75), new[] { "Length" }));
            Assert.Equal(
                new[] { "wallsData[0].begCoordinate.y" },
                ScriptInputMatcher.FindPaths(parameters, new JValue(0), new[] { "y" }));
        }

        [Fact]
        public void ACommonValueIsOnlyFoundUnderItsKey()
        {
            var parameters = JObject.Parse("{\"dryRun\": true, \"count\": 1, \"flip\": true}");

            Assert.Empty(ScriptInputMatcher.FindPaths(parameters, new JValue(true), new[] { "Toggle" }));
            Assert.Empty(ScriptInputMatcher.FindPaths(parameters, new JValue(1), new[] { "Number" }));
            Assert.Equal(
                new[] { "dryRun" },
                ScriptInputMatcher.FindPaths(parameters, new JValue(true), new[] { "DryRun" }));
        }

        [Fact]
        public void AConvertedValueIsNotFound()
        {
            var parameters = JObject.Parse("{\"height\": 3.0}");

            // A slider in millimetres that the component divided by 1000.
            Assert.Empty(ScriptInputMatcher.FindPaths(parameters, new JValue(3000.0), new[] { "Height" }));
        }

        [Fact]
        public void AnInputIsAskedForAndUsed()
        {
            var log = new CommandLog();
            var command = Send(log, "CreateWalls", "{\"wallsData\": [{\"height\": 3.2, \"name\": \"A\"}]}");
            var inputs = new List<ScriptInput>
            {
                new ScriptInput
                {
                    Name = "Wall height", Kind = ScriptInput.Number, Value = 3.2,
                    Minimum = 2, Maximum = 6, Step = 0.1
                },
                // Wired to nothing that was sent: not asked for.
                new ScriptInput { Name = "Unused", Kind = ScriptInput.Boolean, Value = true }
            };

            var script = PythonScriptWriter.Write(
                new[]
                {
                    new ScriptStep("Walls", command,
                        new Dictionary<string, string> { ["wallsData[0].height"] = "Wall height" })
                },
                "Walls",
                null,
                inputs);

            Assert.Contains("{\"height\": inputs[\"Wall height\"], \"name\": \"A\"}", script);
            Assert.Contains("\"name\": \"Wall height\"", script);
            Assert.Contains("\"min\": 2.0", script);
            Assert.DoesNotContain("Unused", script);
            Assert.Contains("inputs = ask_inputs(\"Walls\")", script);
            Assert.Contains("tapir(\"ShowScriptUI\", window)", script);
            Assert.True(
                script.IndexOf("inputs = ask_inputs", StringComparison.Ordinal) <
                script.IndexOf("tapir(\"CreateWalls\"", StringComparison.Ordinal));
        }

        [Fact]
        public void NoInputsNoWindow()
        {
            var log = new CommandLog();
            var command = Send(log, "CreateWalls", "{\"wallsData\": []}");

            var script = PythonScriptWriter.Write(new[] { new ScriptStep("Walls", command) }, "Walls", null);

            Assert.DoesNotContain("ask_inputs", script);
            Assert.DoesNotContain("import json", script);
        }

        [Fact]
        public void AClickedPointIsTakenFromItsAnswer()
        {
            var click = new CommandLog();
            var create = new CommandLog();
            var clicked = Send(click, "GetPointFromUser", "{}",
                "{\"position\": {\"x\": 4.25, \"y\": -1.5, \"z\": 0}}");
            var made = Send(create, "CreateColumns",
                "{\"columnsData\": [{\"origoCoordinates\": {\"x\": 4.25, \"y\": -1.5}, \"height\": 3}]}");

            var script = PythonScriptWriter.Write(
                new[] { new ScriptStep("Click", clicked), new ScriptStep("Columns", made) },
                "Columns",
                null);

            Assert.Contains("r1 = tapir(\"GetPointFromUser\", {})", script);
            Assert.Contains(
                "\"origoCoordinates\": {\"x\": r1[\"position\"][\"x\"], \"y\": r1[\"position\"][\"y\"]}",
                script);
        }

        [Fact]
        public void APickedNameIsTakenFromItsAnswer()
        {
            var pick = new CommandLog();
            var place = new CommandLog();
            var picked = Send(pick, "PickLibraryPart", "{}",
                "{\"libraryPart\": {\"name\": \"Chair 01\", \"typeName\": \"Object\"}}");
            var placed = Send(place, "CreateObjects",
                "{\"objectsData\": [{\"libraryPartName\": \"Chair 01\", \"kind\": \"Object\"}]}");

            var script = PythonScriptWriter.Write(
                new[] { new ScriptStep("Pick", picked), new ScriptStep("Objects", placed) },
                "Objects",
                null);

            Assert.Contains("\"libraryPartName\": r1[\"libraryPart\"][\"name\"]", script);
            // A type is not a name the user picked.
            Assert.Contains("\"kind\": \"Object\"", script.Replace("\n", " "));
            Assert.DoesNotContain("r1[\"libraryPart\"][\"typeName\"]", script);
        }

        [Fact]
        public void PointsOfOtherAnswersAreNotLinked()
        {
            var details = new CommandLog();
            var create = new CommandLog();
            var read = Send(details, "GetDetailsOfElements", "{}",
                "{\"detailsOfElements\": [{\"origin\": {\"x\": 4.25, \"y\": -1.5}}]}");
            var made = Send(create, "CreateColumns",
                "{\"columnsData\": [{\"origoCoordinates\": {\"x\": 4.25, \"y\": -1.5}}]}");

            var script = PythonScriptWriter.Write(
                new[] { new ScriptStep("Read", read), new ScriptStep("Columns", made) },
                "Columns",
                null);

            Assert.Contains("{\"x\": 4.25, \"y\": -1.5}", script);
        }

        [Fact]
        public void WarningsAreWrittenIntoTheScript()
        {
            var log = new CommandLog();
            var command = Send(log, "CreateSlabs", "{\"slabsData\": []}");
            var notes = new List<ExportNote>
            {
                new ExportNote(true,
                    "'Slabs (CreateSlabs)' › Polygon is computed by Kangaroo2 (Solver), which the script " +
                    "does not run. The script has the values they computed in this run. Export again after " +
                    "they change."),
                new ExportNote(false, "'Height' is not asked for.")
            };

            var script = PythonScriptWriter.Write(
                new[] { new ScriptStep("Slabs", command) }, "Slabs", null, null, notes);

            Assert.Contains("# What this script does not do as the Grasshopper definition does:\n" +
                            "# - 'Slabs (CreateSlabs)' › Polygon is computed by Kangaroo2 (Solver), which", script);
            Assert.Contains("#   ", script);
            // Notes that are not warnings stay in the Report.
            Assert.DoesNotContain("'Height' is not asked for.", script);
            Assert.All(script.Split('\n'), line => Assert.True(line.Length <= 100, line));
            // Under the docstring, before the code.
            Assert.True(
                script.IndexOf("# What this script", StringComparison.Ordinal) <
                script.IndexOf("from multiconn_archicad", StringComparison.Ordinal));
        }

        // Writes a sample script with a window and a click, for a check with
        // Python, when asked: TAPIR_INPUT_SAMPLE_SCRIPT=<file> dotnet test
        [Fact]
        public void WritesAnInputSampleWhenAsked()
        {
            var path = Environment.GetEnvironmentVariable("TAPIR_INPUT_SAMPLE_SCRIPT");
            if (string.IsNullOrEmpty(path))
            {
                return;
            }

            var click = new CommandLog();
            var create = new CommandLog();
            var clicked = Send(click, "GetPointFromUser", "{\"prompt\": \"Start of the wall\"}",
                "{\"position\": {\"x\": 4.25, \"y\": -1.5, \"z\": 0}}");
            var made = Send(create, "CreateWalls",
                "{\"wallsData\": [{\"begCoordinate\": {\"x\": 4.25, \"y\": -1.5}, " +
                "\"endCoordinate\": {\"x\": 9.75, \"y\": -1.5}, \"height\": 3.2, " +
                "\"structureType\": \"Basic\", \"flipped\": false}]}",
                "{\"elements\": [{\"elementId\": {\"guid\": \"11111111-2222-3333-4444-555555555555\"}}]}");

            var inputs = new List<ScriptInput>
            {
                new ScriptInput { Name = "Height", Kind = ScriptInput.Number, Value = 3.2, Minimum = 2, Maximum = 6, Step = 0.1 },
                new ScriptInput { Name = "Length", Kind = ScriptInput.Number, Value = 9.75, Minimum = 0, Maximum = 20, Step = 0.05 },
                new ScriptInput
                {
                    Name = "Structure", Kind = ScriptInput.Choice, Value = "Basic",
                    Choices = new List<ScriptChoice>
                    {
                        new ScriptChoice("Basic", "Basic"),
                        new ScriptChoice("Composite", "Composite"),
                        new ScriptChoice("Profile", "Profile")
                    }
                },
                new ScriptInput { Name = "Flip", Kind = ScriptInput.Boolean, Value = false },
                new ScriptInput { Name = "Note </script>", Kind = ScriptInput.Text, Value = "a \"quoted\" note" }
            };

            File.WriteAllText(path, PythonScriptWriter.Write(
                new[]
                {
                    new ScriptStep("Click", clicked),
                    new ScriptStep("Walls", made, new Dictionary<string, string>
                    {
                        ["wallsData[0].height"] = "Height",
                        ["wallsData[0].endCoordinate.x"] = "Length",
                        ["wallsData[0].structureType"] = "Structure",
                        ["wallsData[0].flipped"] = "Flip"
                    })
                },
                "Wall from a click",
                "Sample.gh",
                inputs));
        }
    }
}
