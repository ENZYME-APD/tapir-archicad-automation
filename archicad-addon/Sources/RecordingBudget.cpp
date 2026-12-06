#include "RecordingBudget.hpp"

namespace Recorder {

void RecordingBudget::Reset ()
{
    count = 0;
    bytes = 0;
    truncated = false;
}

Admission RecordingBudget::Admit (size_t commandBytes, size_t answerBytes)
{
    // Once a command was left out, so are the later ones: a script of the commands before it still does what was
    // done until then, one with a gap would not.
    if (truncated || count >= MaxCommands) {
        truncated = true;
        return Admission::Refuse;
    }

    const Admission admission = answerBytes > MaxAnswerBytes ? Admission::KeepWithoutAnswer : Admission::Keep;
    const size_t kept = admission == Admission::Keep ? commandBytes + answerBytes : commandBytes;
    if (kept > MaxRecordingBytes - bytes) {
        truncated = true;
        return Admission::Refuse;
    }

    ++count;
    bytes += kept;
    return admission;
}

}
