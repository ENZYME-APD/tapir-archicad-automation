using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using System.Linq;
using System.Net;
using System.Net.Http;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace TapirGrasshopperPlugin.Types.ArchiCad
{
    public static class ConnectionSettings
    {
        public static int Port
        {
            get => port;
            set => port = value;
        }

        private static int port = 19723;
    }

    public class CommandError
    {
        [JsonProperty("code")]
        public int Code { get; set; }

        [JsonProperty("message")]
        public string Message { get; set; }
    }

    public class CommandResponse
    {
        public string GetErrorMessage()
        {
            if (Error == null || Error.Message == null)
            {
                return "Unknown Error";
            }

            return Error.Message;
        }

        [JsonProperty("succeeded")]
        public bool Succeeded { get; set; }

        [JsonProperty("error")]
        public CommandError Error { get; set; }

        [JsonProperty("result")]
        public JObject Result { get; set; }
    }

    public class ArchicadConnection
    {
        public ArchicadConnection(
            int port)
        {
            mPort = port;
        }

        public CommandResponse SendCommand(
            string commandName,
            JObject commandParameters)
        {
            var task = Task.Run(() => SendCommandAsync(
                commandName,
                commandParameters));
            task.Wait();
            return task.Result;
        }

        public CommandResponse SendAddOnCommand(
            string commandNamespace,
            string commandName,
            JObject commandParameters)
        {
            RemoveNullProperties(commandParameters);

            var task = Task.Run(() => SendAddOnCommandAsync(
                commandNamespace,
                commandName,
                commandParameters));
            task.Wait();
            return task.Result;
        }

        private async Task<CommandResponse> SendCommandAsync(
            string commandName,
            JObject commandParameters)
        {
            try
            {
                var commandObject = JObject.FromObject(
                    new
                    {
                        command = "API." + commandName,
                        parameters = commandParameters
                    });

                CommandResponse result;
                using (HttpContent requestContent = new StringContent(
                           commandObject.ToString(),
                           Encoding.UTF8,
                           "application/json"))
                using (var response = await Client.PostAsync(
                           RequestUri(),
                           requestContent))
                {
                    var responseString =
                        await response.Content.ReadAsStringAsync();

                    result = JsonConvert.DeserializeObject<CommandResponse>(
                        responseString);
                }

                await ReportToRecorderAsync(
                    commandName,
                    commandParameters,
                    result);
                return result;
            }
            catch (Exception e)
            {
                return CreateErrorResponse(e);
            }
        }

        // The port can change between calls (ConnectionSettings.Port), so the
        // address is built per request, not set as BaseAddress of the shared
        // client.
        private Uri RequestUri()
        {
            return new Uri(
                string.Format(
                    "http://127.0.0.1:{0}/",
                    mPort));
        }

        // The Tapir palette's recorder (its Record button) records every Tapir
        // command itself, but Archicad tells it nothing of the official
        // commands (API.*) the plugin sends. So while Tapir records, each one
        // is reported to it with RecordArchicadCommand, with Archicad's answer,
        // and a script saved from the recording sends it too. Whether Tapir
        // records is asked at most every RecorderCheckInterval while it does
        // not; a report's own answer says it while it does. A Tapir without the
        // recorder is asked once per port. Reporting never changes the answer
        // of the command: a failed report is ignored.
        public static bool ReportToRecorder { get; set; } = true;

        internal static TimeSpan RecorderCheckInterval =
            TimeSpan.FromSeconds(2);

        // Tapir does not keep an answer larger than 4 MB, which it holds as
        // UTF-16 text: 2 Mi characters of compact JSON. Such an answer is not
        // sent back to it; the report says resultOmitted instead.
        internal static int RecorderMaxAnswerCharacters = 2 * 1024 * 1024;

        private static readonly TimeSpan RecorderRequestTimeout =
            TimeSpan.FromSeconds(10);

        private class RecorderState
        {
            public bool Available = true;
            public bool Recording;
            public DateTime? CheckedAt;
        }

        private static readonly Dictionary<int, RecorderState> RecorderStates =
            new Dictionary<int, RecorderState>();

        private RecorderState GetRecorderState()
        {
            lock (RecorderStates)
            {
                if (!RecorderStates.TryGetValue(
                        mPort,
                        out var state))
                {
                    state = new RecorderState();
                    RecorderStates[mPort] = state;
                }

                return state;
            }
        }

        // The answer of one of the recorder's Tapir commands, or null when
        // Archicad did not answer it or it failed.
        private async Task<JObject> SendRecorderCommandAsync(
            string commandName,
            JObject parameters)
        {
            try
            {
                var commandObject = new JObject
                {
                    ["command"] = "API.ExecuteAddOnCommand",
                    ["parameters"] = new JObject
                    {
                        ["addOnCommandId"] = new JObject
                        {
                            ["commandNamespace"] = "TapirCommand",
                            ["commandName"] = commandName
                        },
                        ["addOnCommandParameters"] = parameters
                    }
                };

                using (var cancellation =
                       new CancellationTokenSource(RecorderRequestTimeout))
                using (HttpContent requestContent = new StringContent(
                           commandObject.ToString(Formatting.None),
                           Encoding.UTF8,
                           "application/json"))
                using (var response = await Client.PostAsync(
                           RequestUri(),
                           requestContent,
                           cancellation.Token))
                {
                    var answer = JObject.Parse(
                        await response.Content.ReadAsStringAsync());
                    if (answer.Value<bool?>("succeeded") != true)
                    {
                        return null;
                    }

                    var addOnResponse =
                        answer["result"]?["addOnCommandResponse"] as JObject;
                    if (addOnResponse == null ||
                        addOnResponse["error"] != null)
                    {
                        return null;
                    }

                    return addOnResponse;
                }
            }
            catch (Exception)
            {
                return null;
            }
        }

        private async Task<bool> TapirRecordsAsync()
        {
            var state = GetRecorderState();
            if (!ReportToRecorder || !state.Available)
            {
                return false;
            }

            if (!state.Recording &&
                (state.CheckedAt == null ||
                 DateTime.UtcNow - state.CheckedAt.Value >=
                 RecorderCheckInterval))
            {
                var status = await SendRecorderCommandAsync(
                    "GetRecordingStatus",
                    new JObject());
                if (status == null &&
                    await SendRecorderCommandAsync(
                        "GetAddOnVersion",
                        new JObject()) != null)
                {
                    // Tapir answers, but has no recorder (older than 2.1.1).
                    state.Available = false;
                }

                state.Recording = status?.Value<bool?>("isRecording") == true;
                state.CheckedAt = DateTime.UtcNow;
            }

            return state.Recording;
        }

        private async Task ReportToRecorderAsync(
            string commandName,
            JObject commandParameters,
            CommandResponse response)
        {
            try
            {
                // ExecuteAddOnCommand runs a Tapir command, which Tapir records
                // itself.
                if (commandName == "ExecuteAddOnCommand" ||
                    response == null ||
                    !await TapirRecordsAsync())
                {
                    return;
                }

                var recorded = new JObject
                {
                    ["command"] = "API." + commandName,
                    ["parameters"] = commandParameters?.DeepClone() ??
                                     new JObject(),
                    ["succeeded"] = response.Succeeded
                };
                if (response.Succeeded)
                {
                    var result = response.Result ?? new JObject();
                    if (result.ToString(Formatting.None).Length >
                        RecorderMaxAnswerCharacters)
                    {
                        recorded["resultOmitted"] = true;
                    }
                    else
                    {
                        recorded["result"] = result.DeepClone();
                    }
                }
                else if (response.Error != null)
                {
                    recorded["error"] = new JObject
                    {
                        ["code"] = response.Error.Code,
                        ["message"] = response.Error.Message ?? ""
                    };
                }

                var status = await SendRecorderCommandAsync(
                    "RecordArchicadCommand",
                    new JObject { ["commands"] = new JArray(recorded) });

                // No answer: whether Tapir still records is asked again at the
                // next check.
                var state = GetRecorderState();
                state.Recording = status?.Value<bool?>("isRecording") == true;
                state.CheckedAt = DateTime.UtcNow;
            }
            catch (Exception)
            {
            }
        }

        public const int ConnectionFailedErrorCode = 100;
        public const string ConnectionFailedErrorMessage =
            "Failed to connect to Archicad.";
        public const int CommunicationFailedErrorCode = 101;
        public const string CommunicationFailedErrorMessage =
            "Archicad was reached, but the command failed while communicating with it: ";

        // One client for every command: a new HttpClient per call opens a new
        // connection that is only released by the garbage collector. Commands
        // wait as long as Archicad takes (some run for minutes on large
        // projects), as aclib does, instead of HttpClient's default 100 s.
        internal static readonly HttpClient Client = new HttpClient()
        {
            Timeout = Timeout.InfiniteTimeSpan
        };

        // Archicad not running or not listening on the port keeps code 100 and
        // its message, which saved definitions may rely on; any other failure
        // (the connection dropped, an answer that is not valid JSON, ...) gets
        // its own code and says what went wrong.
        internal static CommandResponse CreateErrorResponse(
            Exception e)
        {
            if (IsConnectionFailure(e))
            {
                return new CommandResponse()
                {
                    Succeeded = false,
                    Error = new CommandError()
                    {
                        Code = ConnectionFailedErrorCode,
                        Message = ConnectionFailedErrorMessage
                    },
                    Result = null
                };
            }

            return new CommandResponse()
            {
                Succeeded = false,
                Error = new CommandError()
                {
                    Code = CommunicationFailedErrorCode,
                    Message = CommunicationFailedErrorMessage +
                              e.GetBaseException().Message
                },
                Result = null
            };
        }

        internal static bool IsConnectionFailure(
            Exception e)
        {
            for (var current = e; current != null; current = current.InnerException)
            {
                if (current is AggregateException aggregate &&
                    aggregate.InnerExceptions.Any(IsConnectionFailure))
                {
                    return true;
                }

                if (current is SocketException socketException)
                {
                    switch (socketException.SocketErrorCode)
                    {
                        case SocketError.ConnectionRefused:
                        case SocketError.HostUnreachable:
                        case SocketError.NetworkUnreachable:
                        case SocketError.HostNotFound:
                        case SocketError.AddressNotAvailable:
                            return true;
                    }
                }

                // .NET Framework's HttpClient reports a failed connect as a
                // WebException.
                if (current is WebException webException &&
                    (webException.Status == WebExceptionStatus.ConnectFailure ||
                     webException.Status ==
                     WebExceptionStatus.NameResolutionFailure))
                {
                    return true;
                }
            }

            return false;
        }

        private async Task<CommandResponse> SendAddOnCommandAsync(
            string commandNamespace,
            string commandName,
            JObject commandParameters)
        {
            var parametersObject = JObject.FromObject(
                new
                {
                    addOnCommandId = new { commandNamespace, commandName },
                    addOnCommandParameters = commandParameters
                });
            var result = await SendCommandAsync(
                "ExecuteAddOnCommand",
                parametersObject);
            if (result.Succeeded && result.Result != null)
            {
                result.Result = (JObject)result.Result["addOnCommandResponse"];
            }

            return result;
        }

        // Archicad validates the parameters against the command's input schema,
        // and no Tapir schema accepts null: an optional field the component
        // leaves unset has to be left out, not sent as null. Serializing the
        // parameter objects writes their unset fields as null, so they are
        // dropped here, at every depth, before the command is sent.
        public static void RemoveNullProperties(
            JToken token)
        {
            if (token is JObject obj)
            {
                foreach (var property in obj.Properties().ToList())
                {
                    if (property.Value.Type == JTokenType.Null)
                    {
                        property.Remove();
                    }
                    else
                    {
                        RemoveNullProperties(property.Value);
                    }
                }
            }
            else if (token is JArray array)
            {
                foreach (var item in array)
                {
                    RemoveNullProperties(item);
                }
            }
        }

        private int mPort;
    }
}