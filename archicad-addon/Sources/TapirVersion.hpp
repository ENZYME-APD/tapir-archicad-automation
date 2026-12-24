#pragma once

#include <string>

// Standard C++ only, no Archicad header: tools/tests/test_tapir_version.py compiles this file on its own.
//
// The versions of Tapir: "1.5.10" (or "v1.5.10") of a release and "1.5.10-beta.10962" of a beta, a build of main
// published as a pre-release (beta_release.yml). They compare by number, not as strings, and a beta comes before the
// release of its version. The Tapir Installer compares them the same way (ParseTapirVersion in tapir_installer.py).

// An unparsable version (e.g. the GitHub query failed) is not newer than any.
bool IsNewerTapirVersion (const std::string& version, const std::string& referenceVersion);
bool IsBetaTapirVersion (const std::string& version);
