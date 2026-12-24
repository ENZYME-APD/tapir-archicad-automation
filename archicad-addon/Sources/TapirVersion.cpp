#include "TapirVersion.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <vector>

namespace {

bool IsDigit (const std::string& text, std::size_t i)
{
    return i < text.size () && std::isdigit (static_cast<unsigned char> (text[i])) != 0;
}

unsigned long long ReadNumber (const std::string& text, std::size_t& i)
{
    unsigned long long number = 0;
    while (IsDigit (text, i)) {
        number = number * 10 + static_cast<unsigned long long> (text[i] - '0');
        ++i;
    }
    return number;
}

struct Version {
    std::vector<unsigned long long> components;
    bool                            isBeta = false;
    unsigned long long              betaNumber = 0;
};

Version ParseVersion (const std::string& text)
{
    Version version;
    std::size_t i = 0;
    while (i < text.size () && !IsDigit (text, i)) {
        ++i;
    }
    while (IsDigit (text, i)) {
        version.components.push_back (ReadNumber (text, i));
        if (i < text.size () && text[i] == '.') {
            ++i;
        } else {
            break;
        }
    }
    const std::string betaMark = "-beta.";
    if (!version.components.empty () && text.compare (i, betaMark.size (), betaMark) == 0 && IsDigit (text, i + betaMark.size ())) {
        i += betaMark.size ();
        version.isBeta = true;
        version.betaNumber = ReadNumber (text, i);
    }
    return version;
}

}

bool IsNewerTapirVersion (const std::string& versionText, const std::string& referenceVersionText)
{
    const Version version = ParseVersion (versionText);
    if (version.components.empty ()) {
        return false;
    }
    const Version reference = ParseVersion (referenceVersionText);
    const std::size_t count = std::max (version.components.size (), reference.components.size ());
    for (std::size_t i = 0; i < count; ++i) {
        const unsigned long long component = i < version.components.size () ? version.components[i] : 0;
        const unsigned long long referenceComponent = i < reference.components.size () ? reference.components[i] : 0;
        if (component != referenceComponent) {
            return component > referenceComponent;
        }
    }
    if (version.isBeta != reference.isBeta) {
        return reference.isBeta;
    }
    return version.betaNumber > reference.betaNumber;
}

bool IsBetaTapirVersion (const std::string& version)
{
    return ParseVersion (version).isBeta;
}
