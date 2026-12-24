#pragma once

// The version of this build as the releases are named: ADDON_VERSION ("3.1.1"), and for a beta with its number
// ("3.1.1-beta.10962"), so an update tells one beta from another and from the release of its version. Not what
// GetAddOnVersion returns or a script's min-tapir-version is compared with: those keep to ADDON_VERSION.
const char* OwnTapirVersion ();
