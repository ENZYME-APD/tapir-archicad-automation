#include "OwnVersion.hpp"

#include "AddOnVersion.hpp"
#include "AddOnBuildCommit.hpp"   // changes with every commit, so only this file and AboutDialog.cpp include it

const char* OwnTapirVersion ()
{
    constexpr bool isBeta = sizeof (ADDON_BETA_BUILD) > 1;
    return isBeta ? ADDON_VERSION "-beta." ADDON_BETA_BUILD : ADDON_VERSION;
}
