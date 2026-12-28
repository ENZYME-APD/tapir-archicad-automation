using Newtonsoft.Json.Linq;
using System.Collections.Generic;
using System.Threading;

namespace TapirGrasshopperPlugin.Types.ArchiCad
{
    // One command a component sent to Archicad: what it sent, what Archicad
    // answered, and when, as a number that grows with every command any
    // component sends. The Export Python Script component writes these in the
    // order of that number, which is the order Grasshopper solved them in.
    public sealed class RecordedCommand
    {
        public RecordedCommand(
            long sequence,
            bool isTapirCommand,
            string name,
            JObject parameters,
            bool succeeded,
            JObject response,
            string errorMessage)
        {
            Sequence = sequence;
            IsTapirCommand = isTapirCommand;
            Name = name;
            Parameters = parameters;
            Succeeded = succeeded;
            Response = response;
            ErrorMessage = errorMessage;
        }

        public long Sequence { get; }

        // A Tapir command (TapirCommand namespace), else an official
        // Archicad command (API.<Name>).
        public bool IsTapirCommand { get; }

        public string Name { get; }

        // Exactly what was sent (a copy, so later changes to the object the
        // component built do not change the record). Null when the command
        // was sent without parameters.
        public JObject Parameters { get; }

        public bool Succeeded { get; }

        // Archicad's answer, not copied: it is parsed anew for every call
        // and the components only read it, so the record holds no second
        // copy of a large answer.
        public JObject Response { get; }

        public string ErrorMessage { get; }
    }

    // The commands a component sent in its last solution that sent any. A
    // solution that sends nothing (an Execute component waiting for its
    // button, a Refresh component waiting for a manual refresh) keeps the
    // commands of the one before, so a write done with a button press is
    // still exported after the definition has been solved again.
    public sealed class CommandLog
    {
        private static long _lastSequence;

        private readonly object _lock = new object();
        private readonly List<RecordedCommand> _commands =
            new List<RecordedCommand>();
        private bool _solutionStarted;

        public void StartSolution()
        {
            lock (_lock)
            {
                _solutionStarted = true;
            }
        }

        public void Clear()
        {
            lock (_lock)
            {
                _commands.Clear();
                _solutionStarted = false;
            }
        }

        public void Add(
            bool isTapirCommand,
            string name,
            JObject parameters,
            CommandResponse response)
        {
            var command = new RecordedCommand(
                Interlocked.Increment(ref _lastSequence),
                isTapirCommand,
                name,
                (JObject)parameters?.DeepClone(),
                response != null && response.Succeeded,
                response?.Result,
                response == null || response.Succeeded
                    ? null
                    : response.GetErrorMessage());

            lock (_lock)
            {
                if (_solutionStarted)
                {
                    _commands.Clear();
                    _solutionStarted = false;
                }

                _commands.Add(command);
            }
        }

        public List<RecordedCommand> Commands
        {
            get
            {
                lock (_lock)
                {
                    return new List<RecordedCommand>(_commands);
                }
            }
        }
    }
}
