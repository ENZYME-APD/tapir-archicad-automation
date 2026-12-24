#include "AutomaticUpdateRules.hpp"

bool IsAutomaticUpdateEffective (bool isTurnedOn, bool officeAllows, bool looksByItself)
{
    return isTurnedOn && officeAllows && looksByItself;
}

AutomaticUpdate DecideAutomaticUpdate (const AutomaticUpdateState& state)
{
    if (!state.isPublishedBuild || !IsAutomaticUpdateEffective (state.isTurnedOn, state.officeAllows, state.looksByItself)) {
        return AutomaticUpdate::No;
    }
    if (!state.hasNewerVersion || !state.hasInstaller || state.isPending) {
        return AutomaticUpdate::No;
    }
    if (!state.canReplaceAddOn) {
        return AutomaticUpdate::NeedsAdministrator;
    }
    if (state.earlierAttempts >= MaxAutomaticUpdateAttempts) {
        return AutomaticUpdate::GaveUp;
    }
    return AutomaticUpdate::Start;
}
