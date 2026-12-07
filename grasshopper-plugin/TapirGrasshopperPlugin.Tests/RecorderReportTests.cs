using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading.Tasks;
using TapirGrasshopperPlugin.Types.ArchiCad;
using Xunit;

namespace TapirGrasshopperPlugin.Tests
{
    // How the official commands the plugin sends are reported to the Tapir
    // palette's recorder (RecordArchicadCommand).
    [Collection("ArchicadConnection")]
    public class RecorderReportTests
    {
        public RecorderReportTests()
        {
            ArchicadConnection.ReportToRecorder = true;
            ArchicadConnection.RecorderCheckInterval = TimeSpan.Zero;
            ArchicadConnection.RecorderMaxAnswerCharacters = 2 * 1024 * 1024;
        }

        [Fact]
        public void OfficialCommandsAreReportedWhileTapirRecords()
        {
            using (var archicad = new FakeArchicad { Recording = true })
            {
                var connection = new ArchicadConnection(archicad.Port);

                var response = connection.SendCommand(
                    "GetSelectedElements",
                    new JObject { ["a"] = 1 });
                connection.SendCommand("Fails", new JObject());

                Assert.True(response.Succeeded);
                Assert.Equal("API.GetSelectedElements", (string)response.Result["echo"]);
                Assert.Equal(2, archicad.Recorded.Count);
                Assert.Equal("API.GetSelectedElements", (string)archicad.Recorded[0]["command"]);
                Assert.Equal(1, (int)archicad.Recorded[0]["parameters"]["a"]);
                Assert.True((bool)archicad.Recorded[0]["succeeded"]);
                Assert.Equal("API.GetSelectedElements", (string)archicad.Recorded[0]["result"]["echo"]);
                Assert.Equal("API.Fails", (string)archicad.Recorded[1]["command"]);
                Assert.False((bool)archicad.Recorded[1]["succeeded"]);
                Assert.Equal(4001, (int)archicad.Recorded[1]["error"]["code"]);
            }
        }

        [Fact]
        public void AnAnswerTapirWouldNotKeepIsNotSentBack()
        {
            using (var archicad = new FakeArchicad { Recording = true })
            {
                ArchicadConnection.RecorderMaxAnswerCharacters =
                    "{\"echo\":\"API.Small\"}".Length;
                var connection = new ArchicadConnection(archicad.Port);

                connection.SendCommand("Small", new JObject());
                var response = connection.SendCommand("Larger", new JObject());

                Assert.Equal("API.Larger", (string)response.Result["echo"]);
                Assert.Equal(2, archicad.Recorded.Count);
                Assert.Equal("API.Small", (string)archicad.Recorded[0]["result"]["echo"]);
                Assert.Null(archicad.Recorded[1]["result"]);
                Assert.True((bool)archicad.Recorded[1]["resultOmitted"]);
                Assert.True((bool)archicad.Recorded[1]["succeeded"]);
            }
        }

        [Fact]
        public void TapirCommandsAreNotReported()
        {
            using (var archicad = new FakeArchicad { Recording = true })
            {
                var response = new ArchicadConnection(archicad.Port).SendAddOnCommand(
                    "TapirCommand",
                    "CreateWalls",
                    new JObject());

                Assert.Equal("CreateWalls", (string)response.Result["done"]);
                Assert.Empty(archicad.Recorded);
                Assert.DoesNotContain("RecordArchicadCommand", archicad.Received);
            }
        }

        [Fact]
        public void NothingIsReportedWhileTapirDoesNotRecord()
        {
            using (var archicad = new FakeArchicad())
            {
                var connection = new ArchicadConnection(archicad.Port);

                connection.SendCommand("GetSelectedElements", new JObject());
                Assert.Empty(archicad.Recorded);

                archicad.Recording = true;
                connection.SendCommand("GetSelectedElements", new JObject());
                Assert.Single(archicad.Recorded);

                archicad.Recording = false;
                connection.SendCommand("GetSelectedElements", new JObject());
                connection.SendCommand("GetSelectedElements", new JObject());
                Assert.Single(archicad.Recorded);
            }
        }

        [Fact]
        public void ATapirWithoutRecorderIsAskedOnce()
        {
            using (var archicad = new FakeArchicad { HasRecorder = false })
            {
                var connection = new ArchicadConnection(archicad.Port);

                for (var i = 0; i < 3; i++)
                {
                    Assert.True(connection.SendCommand("GetSelectedElements", new JObject()).Succeeded);
                }

                Assert.Single(archicad.Received, "GetRecordingStatus");
            }
        }

        [Fact]
        public void ReportToRecorderFalseReportsNothing()
        {
            using (var archicad = new FakeArchicad { Recording = true })
            {
                ArchicadConnection.ReportToRecorder = false;

                new ArchicadConnection(archicad.Port).SendCommand("GetSelectedElements", new JObject());

                Assert.Equal(new[] { "API.GetSelectedElements" }, archicad.Received);
            }
        }

        // Answers the official commands with {"echo": <command>} (API.Fails
        // fails), and the recorder's Tapir commands as Tapir does. One request
        // per connection, so it needs no keep-alive.
        private sealed class FakeArchicad : IDisposable
        {
            public FakeArchicad()
            {
                mListener = new TcpListener(IPAddress.Loopback, 0);
                mListener.Start();
                Port = ((IPEndPoint)mListener.LocalEndpoint).Port;
                mServing = Task.Run(Serve);
            }

            public int Port { get; }
            public bool HasRecorder { get; set; } = true;
            public bool Recording { get; set; }
            public List<string> Received { get; } = new List<string>();
            public List<JObject> Recorded { get; } = new List<JObject>();

            public void Dispose()
            {
                mListener.Stop();
                try
                {
                    mServing.Wait(TimeSpan.FromSeconds(5));
                }
                catch (AggregateException)
                {
                }
            }

            private JObject Status()
            {
                return new JObject
                {
                    ["isRecording"] = Recording,
                    ["commandCount"] = Recorded.Count,
                    ["truncated"] = false
                };
            }

            private JObject Answer(
                JObject request)
            {
                var command = (string)request["command"];
                if (command != "API.ExecuteAddOnCommand")
                {
                    Received.Add(command);
                    if (command == "API.Fails")
                    {
                        return JObject.Parse("{\"succeeded\":false,\"error\":{\"code\":4001,\"message\":\"It failed.\"}}");
                    }

                    return new JObject
                    {
                        ["succeeded"] = true,
                        ["result"] = new JObject { ["echo"] = command }
                    };
                }

                var tapir = (string)request["parameters"]["addOnCommandId"]["commandName"];
                Received.Add(tapir);
                JObject response;
                if (tapir == "GetAddOnVersion")
                {
                    response = new JObject { ["version"] = "2.2.1" };
                }
                else if (!HasRecorder)
                {
                    return JObject.Parse("{\"succeeded\":false,\"error\":{\"code\":4002,\"message\":\"Unknown command.\"}}");
                }
                else if (tapir == "GetRecordingStatus")
                {
                    response = Status();
                }
                else if (tapir == "RecordArchicadCommand")
                {
                    if (Recording)
                    {
                        foreach (JObject item in (JArray)request["parameters"]["addOnCommandParameters"]["commands"])
                        {
                            Recorded.Add(item);
                        }
                    }

                    response = Status();
                }
                else
                {
                    response = new JObject { ["done"] = tapir };
                }

                return new JObject
                {
                    ["succeeded"] = true,
                    ["result"] = new JObject { ["addOnCommandResponse"] = response }
                };
            }

            private async Task Serve()
            {
                while (true)
                {
                    TcpClient client;
                    try
                    {
                        client = await mListener.AcceptTcpClientAsync();
                    }
                    catch (Exception)
                    {
                        return;
                    }

                    using (client)
                    using (var stream = client.GetStream())
                    {
                        var request = JObject.Parse(await ReadBody(stream));
                        var bodyBytes = Encoding.UTF8.GetBytes(Answer(request).ToString());
                        var header = Encoding.ASCII.GetBytes(
                            "HTTP/1.1 200 OK\r\n" +
                            "Content-Type: application/json\r\n" +
                            "Content-Length: " + bodyBytes.Length + "\r\n" +
                            "Connection: close\r\n\r\n");
                        await stream.WriteAsync(header, 0, header.Length);
                        await stream.WriteAsync(bodyBytes, 0, bodyBytes.Length);
                        await stream.FlushAsync();
                    }
                }
            }

            private static async Task<string> ReadBody(
                NetworkStream stream)
            {
                var received = new MemoryStream();
                var buffer = new byte[4096];
                var contentLength = -1;
                var headerEnd = -1;
                while (headerEnd < 0 || received.Length < headerEnd + contentLength)
                {
                    var read = await stream.ReadAsync(buffer, 0, buffer.Length);
                    if (read == 0)
                    {
                        break;
                    }

                    received.Write(buffer, 0, read);
                    if (headerEnd < 0)
                    {
                        var text = Encoding.ASCII.GetString(received.ToArray());
                        var end = text.IndexOf("\r\n\r\n", StringComparison.Ordinal);
                        if (end >= 0)
                        {
                            headerEnd = end + 4;
                            contentLength = 0;
                            foreach (var line in text.Substring(0, end).Split("\r\n"))
                            {
                                if (line.StartsWith("Content-Length:", StringComparison.OrdinalIgnoreCase))
                                {
                                    contentLength = int.Parse(line.Substring(15).Trim());
                                }
                            }
                        }
                    }
                }

                var bytes = received.ToArray();
                return Encoding.UTF8.GetString(bytes, headerEnd, bytes.Length - headerEnd);
            }

            private readonly TcpListener mListener;
            private readonly Task mServing;
        }
    }
}
