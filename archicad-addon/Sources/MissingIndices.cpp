#include "MissingIndices.hpp"
#include "ElementFieldTable.hpp"
#include "MigrationHelper.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

using namespace ElementFields;

bool AttributeIndexExists (API_AttrTypeID attributeType, Int32 index)
{
    API_Attribute attribute = {};
    attribute.header.typeID = attributeType;
    attribute.header.index = ACAPI_CreateAttributeIndex (index);
    if (ACAPI_Attribute_Get (&attribute) != NoError) {
        return false;
    }
    DisposeAttribute (attribute);
    return true;
}

namespace {

bool LibraryPartExists (Int32 libInd)
{
    if (libInd <= 0) {
        return false;
    }
    API_LibPart libPart = {};
    libPart.index = libInd;
    const GSErrCode err = ACAPI_LibraryPart_Get (&libPart);
    if (libPart.location != nullptr) {
        delete libPart.location;
    }
    return err == NoError;
}

// The missing indices found so far, and where the values of the tool defaults came from.
class MissingIndices
{
public:
    explicit MissingIndices (const GS::UniString& defaultsSourceIn) : defaultsSource (defaultsSourceIn) {}

    // fromDefaults: 1 when the value is the tool default's, 0 when it is not, -1 when the defaults
    // could not be read.
    void Add (const GS::UniString& what, Int32 value, const GS::UniString& field, int fromDefaults, bool isLibraryPart)
    {
        const GS::UniString source = fromDefaults > 0 ? defaultsSource : (fromDefaults == 0 ? GS::UniString ("the request") : defaultsSource + " or the request");
        text += GS::UniString (text.IsEmpty () ? "" : "; ") + what + GS::UniString::Printf (" %d (", static_cast<int> (value)) + field + ", from " + source + ")";
        libraryPartMissing = libraryPartMissing || isLibraryPart;
    }

    void CheckLibraryPart (Int32 libInd, const Int32* defaultLibInd, const GS::UniString& field)
    {
        if (!LibraryPartExists (libInd)) {
            Add ("library part", libInd, field, defaultLibInd == nullptr ? -1 : (*defaultLibInd == libInd ? 1 : 0), true);
        }
    }

    GS::UniString text;
    bool libraryPartMissing = false;

private:
    GS::UniString defaultsSource;
};

// The attribute type of an attribute index field of the element field table, from its name, as the
// DevKit names them (ltypeInd, contLtype, belowViewLineType, sectFill, buildingMaterial, refMat, ...).
// False for a name it does not know.
bool GetAttributeTypeOfField (const std::string& name, API_AttrTypeID& typeID, const char*& noun)
{
    std::string lower = name;
    std::transform (lower.begin (), lower.end (), lower.begin (), [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });
    const auto has = [&lower] (const char* part) { return lower.find (part) != std::string::npos; };
    if (has ("layer")) {
        typeID = API_LayerID;               noun = "layer";
    } else if (has ("ltype") || has ("linetype")) {
        typeID = API_LinetypeID;            noun = "line type";
    } else if (has ("fill")) {
        typeID = API_FilltypeID;            noun = "fill";
    } else if (has ("buildingmaterial")) {
        typeID = API_BuildingMaterialID;    noun = "building material";
    } else if (lower == "composite") {
        typeID = API_CompositeID;           noun = "composite";
    } else if (lower == "profileattr") {
        typeID = API_ProfileID;             noun = "profile";
    } else if (lower == "catind") {
        typeID = API_ZoneCatID;             noun = "zone category";
    } else if (lower == "pentableindex") {
        typeID = API_PenTableID;            noun = "pen table";
    } else if (has ("mat")) {
        typeID = API_MaterialID;            noun = "surface";
    } else {
        return false;
    }
    return true;
}

Int64 ReadSignedField (const char* p, UInt32 size)
{
    switch (size) {
        case 1:  { signed char v = 0; std::memcpy (&v, p, 1); return v; }
        case 2:  { Int16 v = 0; std::memcpy (&v, p, 2); return v; }
        case 4:  { Int32 v = 0; std::memcpy (&v, p, 4); return v; }
        default: { Int64 v = 0; std::memcpy (&v, p, 8); return v; }
    }
}

// The index of an attribute index field, or 0 for an overridden attribute without a value.
Int32 ReadAttributeIndexField (const FieldInfo& field, const char* base)
{
    const char* p = base + field.offset;
    if (field.kind == FieldKind::AttributeIndex) {
        return GetAttributeIndex (*reinterpret_cast<const API_AttributeIndex*> (p));
    }
#if defined (ServerMainVers_2900)
    if (field.kind == FieldKind::OverriddenAttribute) {
        API_OverriddenAttribute attribute = {};
        std::memcpy (&attribute, p, sizeof (attribute));
        return attribute.hasValue ? GetAttributeIndex (attribute.value) : 0;
    }
#endif
    return 0;
}

// A composite, a building material or a profile is used only with its structure type (the
// modelElemStructureType next to it), so the other two are left as the defaults had them.
bool IsUsedByStructure (const FieldTable& table, const char* base, const std::string& path)
{
    const size_t dot = path.rfind ('.');
    const std::string prefix = dot == std::string::npos ? std::string () : path.substr (0, dot + 1);
    const std::string name = dot == std::string::npos ? path : path.substr (dot + 1);
    Int64 needed = -1;
    if (name == "composite") {
        needed = API_CompositeStructure;
    } else if (name == "buildingMaterial") {
        needed = API_BasicStructure;
    } else if (name == "profileAttr") {
        needed = API_ProfileStructure;
    } else {
        return true;
    }
    const std::string structurePath = prefix + "modelElemStructureType";
    for (UInt32 i = 0; i < table.count; ++i) {
        if (structurePath == table.fields[i].path) {
            return ReadSignedField (base + table.fields[i].offset, table.fields[i].size) == needed;
        }
    }
    return true;
}

// The attribute indices of a struct of the element field table (Archicad 29 and later), at base, with
// its tool default's struct at defaultsBase (nullptr when unknown). Fields of unions and the read-only
// ones are left out.
void CheckAttributeFields (API_ElemTypeID typeID, const char* base, const char* defaultsBase, const GS::UniString& prefix, MissingIndices& result)
{
    const FieldTable* table = GetFieldTable (typeID);
    if (table == nullptr) {
        return;
    }
    for (UInt32 i = 0; i < table->count; ++i) {
        const FieldInfo& field = table->fields[i];
        if ((field.kind != FieldKind::AttributeIndex && field.kind != FieldKind::OverriddenAttribute) || field.readOnly || field.variant != nullptr) {
            continue;
        }
        const std::string path (field.path);
        const size_t dot = path.rfind ('.');
        API_AttrTypeID attributeType = API_LayerID;
        const char* noun = nullptr;
        if (!GetAttributeTypeOfField (dot == std::string::npos ? path : path.substr (dot + 1), attributeType, noun) || !IsUsedByStructure (*table, base, path)) {
            continue;
        }
        const Int32 index = ReadAttributeIndexField (field, base);
        if (index <= 0 || AttributeIndexExists (attributeType, index)) {
            continue;
        }
        const int fromDefaults = defaultsBase == nullptr ? -1 : (ReadAttributeIndexField (field, defaultsBase) == index ? 1 : 0);
        result.Add (noun, index, prefix + table->unionMember + "." + field.path, fromDefaults, false);
    }
}

template <typename T>
UInt32 GetMemoArraySize (const T* items)
{
    return items == nullptr ? 0 : static_cast<UInt32> (BMGetPtrSize (reinterpret_cast<GSConstPtr> (items)) / static_cast<GSSize> (sizeof (T)));
}

void CheckCurtainWallPart (bool hasSymbol, Int32 libInd, const Int32* defaultLibInd, const GS::UniString& field, MissingIndices& result)
{
    if (hasSymbol || libInd != 0) {
        result.CheckLibraryPart (libInd, defaultLibInd, field);
    }
}

// The library parts of the element: the one of an object, a lamp, an opening or a symbol label, and
// the frames, panels, junction and accessory of a curtain wall with the classes of its memo.
void CheckLibraryParts (const API_Element& element, const API_Element* defaults, const API_ElementMemo* memo, const API_ElementMemo* defaultsMemo, MissingIndices& result)
{
    switch (GetElemTypeId (element.header)) {
        case API_ObjectID:
            result.CheckLibraryPart (element.object.libInd, defaults != nullptr ? &defaults->object.libInd : nullptr, "object.libInd");
            break;
        case API_LampID:
            result.CheckLibraryPart (element.lamp.libInd, defaults != nullptr ? &defaults->lamp.libInd : nullptr, "lamp.libInd");
            break;
        case API_WindowID:
            result.CheckLibraryPart (element.window.openingBase.libInd, defaults != nullptr ? &defaults->window.openingBase.libInd : nullptr, "window.openingBase.libInd");
            break;
        case API_DoorID:
            result.CheckLibraryPart (element.door.openingBase.libInd, defaults != nullptr ? &defaults->door.openingBase.libInd : nullptr, "door.openingBase.libInd");
            break;
        case API_SkylightID:
            result.CheckLibraryPart (element.skylight.openingBase.libInd, defaults != nullptr ? &defaults->skylight.openingBase.libInd : nullptr, "skylight.openingBase.libInd");
            break;
        case API_LabelID:
            if (element.label.labelClass == APILblClass_Symbol) {
                result.CheckLibraryPart (element.label.u.symbol.libInd, defaults != nullptr && defaults->label.labelClass == APILblClass_Symbol ? &defaults->label.u.symbol.libInd : nullptr, "label.u.symbol.libInd");
            }
            break;
        case API_CurtainWallID: {
            const API_CurtainWallType& cw = element.curtainWall;
            const API_CurtainWallType* defaultCw = defaults != nullptr ? &defaults->curtainWall : nullptr;
            CheckCurtainWallPart (cw.cornerFrameData.hasSymbol, cw.cornerFrameData.libInd, defaultCw != nullptr ? &defaultCw->cornerFrameData.libInd : nullptr, "curtainWall.cornerFrameData.libInd", result);
            CheckCurtainWallPart (cw.boundaryFrameData.hasSymbol, cw.boundaryFrameData.libInd, defaultCw != nullptr ? &defaultCw->boundaryFrameData.libInd : nullptr, "curtainWall.boundaryFrameData.libInd", result);
            CheckCurtainWallPart (cw.junctionData.hasSymbol, cw.junctionData.libInd, defaultCw != nullptr ? &defaultCw->junctionData.libInd : nullptr, "curtainWall.junctionData.libInd", result);
            CheckCurtainWallPart (cw.accessoryData.hasSymbol, cw.accessoryData.libInd, defaultCw != nullptr ? &defaultCw->accessoryData.libInd : nullptr, "curtainWall.accessoryData.libInd", result);
            if (memo == nullptr) {
                break;
            }
            const UInt32 nFrames = GetMemoArraySize (memo->cWallFrameDefaults);
            const UInt32 nDefaultFrames = defaultsMemo != nullptr ? GetMemoArraySize (defaultsMemo->cWallFrameDefaults) : 0;
            for (UInt32 i = 0; i < nFrames; ++i) {
                const API_CWFrameType& frame = memo->cWallFrameDefaults[i];
                const API_CWFrameType* defaultFrame = i < nDefaultFrames ? &defaultsMemo->cWallFrameDefaults[i] : nullptr;
                const GS::UniString prefix = GS::UniString::Printf ("memo.cWallFrameDefaults[%u].", i);
                CheckCurtainWallPart (frame.hasSymbol, frame.libInd, defaultFrame != nullptr ? &defaultFrame->libInd : nullptr, prefix + "libInd", result);
                CheckAttributeFields (API_CurtainWallFrameID, reinterpret_cast<const char*> (&frame), reinterpret_cast<const char*> (defaultFrame), prefix, result);
            }
            const UInt32 nPanels = GetMemoArraySize (memo->cWallPanelDefaults);
            const UInt32 nDefaultPanels = defaultsMemo != nullptr ? GetMemoArraySize (defaultsMemo->cWallPanelDefaults) : 0;
            for (UInt32 i = 0; i < nPanels; ++i) {
                const API_CWPanelType& panel = memo->cWallPanelDefaults[i];
                const API_CWPanelType* defaultPanel = i < nDefaultPanels ? &defaultsMemo->cWallPanelDefaults[i] : nullptr;
                const GS::UniString prefix = GS::UniString::Printf ("memo.cWallPanelDefaults[%u].", i);
                CheckCurtainWallPart (panel.hasSymbol, panel.libInd, defaultPanel != nullptr ? &defaultPanel->libInd : nullptr, prefix + "libInd", result);
                CheckAttributeFields (API_CurtainWallPanelID, reinterpret_cast<const char*> (&panel), reinterpret_cast<const char*> (defaultPanel), prefix, result);
            }
            break;
        }
        default:
            break;
    }
}

}

GS::UniString GetMissingIndicesOfNewElement (GSErrCode err,
                                             const API_Element& element,
                                             const API_ElementMemo* memo,
                                             const API_SubElement* marker,
                                             const GS::ObjectState* item)
{
    const API_ElemTypeID typeID = GetElemTypeId (element.header);
    const GS::UniString typeName = GetElementTypeNonLocalizedName (typeID);

    // The tool defaults now, with the favorite of the item applied when it named one: a value equal
    // to theirs came from them.
    API_Element defaults = {};
#ifdef ServerMainVers_2600
    defaults.header.type = element.header.type;
#else
    defaults.header.typeID = element.header.typeID;
    defaults.header.variationID = element.header.variationID;
#endif
    API_ElementMemo defaultsMemo = {};
    API_SubElement defaultsMarker = {};
    const GS::OnExit disposeDefaults ([&] () {
        ACAPI_DisposeElemMemoHdls (&defaultsMemo);
        ACAPI_DisposeElemMemoHdls (&defaultsMarker.memo);
    });
    bool haveDefaults = false;
    if (marker != nullptr) {
        defaultsMarker.subType = marker->subType;
        haveDefaults = ACAPI_Element_GetDefaultsExt (&defaults, &defaultsMemo, 1UL, &defaultsMarker) == NoError;
    } else {
        haveDefaults = ACAPI_Element_GetDefaults (&defaults, &defaultsMemo) == NoError;
    }

    GS::UniString favoriteName;
    const bool hasFavorite = item != nullptr && item->Get ("favoriteName", favoriteName) && !favoriteName.IsEmpty ();
    MissingIndices result (hasFavorite ? "the favorite '" + favoriteName + "'" : "the " + typeName + " tool defaults");

    const Int32 layer = GetAttributeIndex (element.header.layer);
    if (!AttributeIndexExists (API_LayerID, layer)) {
        result.Add ("layer", layer, "header.layer", haveDefaults ? (GetAttributeIndex (defaults.header.layer) == layer ? 1 : 0) : -1, false);
    }
    CheckAttributeFields (typeID, reinterpret_cast<const char*> (&element), haveDefaults ? reinterpret_cast<const char*> (&defaults) : nullptr, GS::UniString (), result);
    CheckLibraryParts (element, haveDefaults ? &defaults : nullptr, memo, haveDefaults ? &defaultsMemo : nullptr, result);
    if (marker != nullptr) {
        const API_Element* defaultMarkerElem = haveDefaults ? &defaultsMarker.subElem : nullptr;
        const Int32 libInd = marker->subElem.object.libInd;
        if (libInd != 0) {
            result.CheckLibraryPart (libInd, defaultMarkerElem != nullptr ? &defaultMarkerElem->object.libInd : nullptr, "marker.object.libInd");
        }
        CheckAttributeFields (API_ObjectID, reinterpret_cast<const char*> (&marker->subElem), reinterpret_cast<const char*> (defaultMarkerElem), "marker.", result);
    }

    if (!result.text.IsEmpty ()) {
        GS::UniString text = " These indices of the new " + typeName + " are not in this project: " + result.text + ".";
        if (result.libraryPartMissing) {
            Int32 partCount = 0;
            if (ACAPI_LibraryPart_GetNum (&partCount) == NoError) {
                text += GS::UniString::Printf (" %d library parts are loaded.", static_cast<int> (partCount));
            }
        }
        return text;
    }
    if (err == APIERR_BADINDEX) {
        return " Archicad named no index that this project lacks: the layer" + GS::UniString (IsAvailable () ? ", the attributes" : "") +
            " and the library parts of the new " + typeName + " are all in the project.";
    }
    return {};
}
