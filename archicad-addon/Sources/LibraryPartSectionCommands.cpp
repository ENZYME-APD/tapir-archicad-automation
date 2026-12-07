#include "LibraryPartSectionCommands.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"
#include "LibraryPartEditing.hpp"

#include <vector>

#ifdef ServerMainVers_2800
#include "ACAPI/Library/LibraryManager.hpp"
#include "ACAPI/Library/GSMObject.hpp"
#endif

// The section functions are ACAPI_LibraryPart_* from Archicad 27 (ACAPinc.h) and ACAPI_LibPart_*
// with the same parameters before, the split ElementCommands.cpp makes for TAPIR_Polygon_TriangulatePoly.
static GSErrCode TAPIR_LibraryPart_GetSection (Int32 libInd, API_LibPartSection* section, GSHandle* sectionHdl, GS::UniString* sectionStr)
{
#ifdef ServerMainVers_2700
    return ACAPI_LibraryPart_GetSection (libInd, section, sectionHdl, sectionStr);
#else
    return ACAPI_LibPart_GetSection (libInd, section, sectionHdl, sectionStr);
#endif
}

static GSErrCode TAPIR_LibraryPart_UpdateSection (Int32 libInd, const API_LibPartSection* section, GSHandle sectionHdl, GS::UniString* sectionStr)
{
#ifdef ServerMainVers_2700
    return ACAPI_LibraryPart_UpdateSection (libInd, section, sectionHdl, sectionStr);
#else
    return ACAPI_LibPart_UpdateSection (libInd, section, sectionHdl, sectionStr);
#endif
}

static GSErrCode TAPIR_LibraryPart_ShapePrims (Int32 libInd, const API_Guid& instanceElemGuid, short gdlContext, ShapePrimsProc* shapePrimsProc)
{
#ifdef ServerMainVers_2700
    return ACAPI_LibraryPart_ShapePrims (libInd, instanceElemGuid, gdlContext, shapePrimsProc);
#else
    return ACAPI_LibPart_ShapePrims (libInd, instanceElemGuid, gdlContext, shapePrimsProc);
#endif
}

// Finds a loaded library part by its name, as ResolveLibraryPartName in ElementCreationCommands.cpp
// does, but placeable or not. The name is the one without the file extension; a trailing ".gsm"
// is dropped when the full name finds nothing. fileName, when given, gets the file name of the
// part (with extension), the name the Library Manager of Archicad 28 finds it by.
static GSErrCode FindLibraryPartIndexByName (const GS::UniString& name, Int32& libInd, GS::UniString* fileName = nullptr)
{
    GS::Array<GS::UniString> candidates;
    candidates.Push (name);
    const USize length = name.GetLength ();
    if (length > 4 && GS::UniString (name.GetSubstring (length - 4, 4)).Compare (".gsm", CaseInsensitive) == GS::UniString::Equal) {
        candidates.Push (GS::UniString (name.GetSubstring (0, length - 4)));
    }

    GSErrCode err = APIERR_BADNAME;
    for (const GS::UniString& candidate : candidates) {
        API_LibPart libPart = {};
        GS::ucscpy (libPart.docu_UName, candidate.ToUStr ());
        err = ACAPI_LibraryPart_Search (&libPart, false, false);
        if (err == NoError && fileName != nullptr && libPart.location != nullptr) {
            IO::Name lastLocalName;
            if (libPart.location->GetLastLocalName (&lastLocalName) == NoError) {
                *fileName = lastLocalName.ToString ();
            }
        }
        delete libPart.location;
        if (err == NoError) {
            libInd = libPart.index;
            return NoError;
        }
    }
    return err;
}

// UpdateLibraryPartSections

struct LibraryPartTextSectionType
{
    const char* name;
    GSType      sectType;
};

// The text sections of a library part, by the section type constants of APIdefs_LibraryParts.h.
static const LibraryPartTextSectionType libraryPartTextSectionTypes[] = {
    { "MasterScript",    API_Sect1DScript },
    { "2DScript",        API_Sect2DScript },
    { "3DScript",        API_Sect3DScript },
    { "ParameterScript", API_SectVLScript },
    { "UIScript",        API_SectUIScript },
    { "Comment",         API_SectComText },
    { "Keywords",        API_SectKeywords },
    { "Copyright",       API_SectCopyright }
};

static bool GetLibraryPartTextSectionType (const GS::UniString& name, GSType& sectType)
{
    for (const LibraryPartTextSectionType& sectionType : libraryPartTextSectionTypes) {
        if (name == sectionType.name) {
            sectType = sectionType.sectType;
            return true;
        }
    }
    return false;
}

// Archicad may store a script with other line endings than it was given, so the read-back
// compares the texts with the line endings normalized, as ElementCreationCommands.cpp does.
static GS::UniString NormalizeLineEndings (const GS::UniString& text)
{
    GS::UniString normalized = text;
    normalized.ReplaceAll ("\r\n", "\n");
    normalized.ReplaceAll ("\r", "\n");
    return normalized;
}

// Whether the object of the part in the loaded library is editable, so the section functions can
// change it. Archicad does not report a part of the embedded library of a saved project, or one made
// by CreateLibraryPartFromElements, editable (#3509); such a part is changed in a file instead
// (LibraryPartFileChanges), as SetLibraryPartScripts does. The check needs the Library Manager of
// Archicad 28; before that the section functions themselves report a part they cannot change.
static GSErrCode IsLibraryPartEditableInLibrary (const GS::UniString& name, const GS::UniString& fileName, bool& editable, GS::UniString& errorMessage)
{
    editable = true;
#ifdef ServerMainVers_2800
    auto libraryManager = ACAPI::Library::GetLibraryManager ();
    if (libraryManager.IsErr ()) {
        errorMessage = "Failed to get the Library Manager.";
        return libraryManager.UnwrapErr ().kind;
    }
    auto libPart = libraryManager->GetLibPartByName (fileName);
    if (libPart.IsErr ()) {
        errorMessage = "Failed to check whether the library part '" + name + "' is editable, nothing was changed.";
        return libPart.UnwrapErr ().kind;
    }
    auto gsmObject = libraryManager->GetGSMObjectOfLibPart (libPart.Unwrap ());
    if (gsmObject.IsErr ()) {
        errorMessage = "Failed to get the GSM object of the library part '" + name + "', nothing was changed.";
        return gsmObject.UnwrapErr ().kind;
    }
    editable = gsmObject->IsEditable ();
#else
    UNUSED_PARAMETER (name);
    UNUSED_PARAMETER (fileName);
    UNUSED_PARAMETER (errorMessage);
#endif
    return NoError;
}

#ifdef ServerMainVers_2800
using LibraryPartTextSectionSetter = std::function<ACAPI::Result<void> (ACAPI::Library::GSMObject::Modifier&, const GS::UniString&)>;

// The GSMObject::Modifier function that writes the text section of sectType, for a part changed in
// a file: the scripts are set as SetLibraryPartScripts sets them; the Comment section is the
// description of the object. Empty for a section the Modifier has no function for (the Copyright
// section holds the author and the license, which SetLibraryPartMetadata sets one by one). The
// read-back after the change shows whether it took effect.
static LibraryPartTextSectionSetter GetLibraryPartTextSectionSetter (GSType sectType)
{
    using ACAPI::Library::GSMObject;
    const char* scriptKey = nullptr;
    switch (sectType) {
        case API_Sect1DScript: scriptKey = "master"; break;
        case API_Sect2DScript: scriptKey = "2d"; break;
        case API_Sect3DScript: scriptKey = "3d"; break;
        case API_SectVLScript: scriptKey = "parameter"; break;
        case API_SectUIScript: scriptKey = "interface"; break;
        case API_SectComText:  return [] (GSMObject::Modifier& modifier, const GS::UniString& text) { return modifier.SetDescription (text); };
        case API_SectKeywords: return [] (GSMObject::Modifier& modifier, const GS::UniString& text) { return modifier.SetKeywords (text); };
        default:               return nullptr;
    }
    const LibraryPartScriptSection* script = FindLibraryPartScriptSection (scriptKey);
    if (script == nullptr) {
        return nullptr;
    }
    return script->set;
}

// Reads the keywords of a part changed in a file back with GSMObject::GetKeywords, the getter of what
// SetKeywords writes: Archicad need not give the keywords of such a part as a Keywords section (#3509).
// Returns the failure when they are not the text, else nothing.
static GS::Optional<GS::ObjectState> ReadBackLibraryPartKeywords (const ACAPI::Library::LibraryManager& libraryManager, const GS::UniString& fileName, const GS::UniString& name, const GS::UniString& typeName, const GS::UniString& text)
{
    const GS::UniString failure = "The '" + typeName + "' section of the library part '" + name + "' does not have the new text after the update.";
    auto libPart = GetLibPartByAnyName (libraryManager, fileName);
    if (libPart.IsErr ()) {
        return CreateFailedExecutionResult (libPart.UnwrapErr ().kind, failure);
    }
    auto gsmObject = libraryManager.GetGSMObjectOfLibPart (libPart.Unwrap ());
    if (gsmObject.IsErr ()) {
        return CreateFailedExecutionResult (gsmObject.UnwrapErr ().kind, failure);
    }
    auto keywords = gsmObject->GetKeywords ();
    if (keywords.IsErr ()) {
        return CreateFailedExecutionResult (keywords.UnwrapErr ().kind, failure);
    }
    if (NormalizeLineEndings (keywords.Unwrap ()) != NormalizeLineEndings (text)) {
        return CreateFailedExecutionResult (APIERR_GENERAL, failure);
    }
    return GS::NoValue;
}
#endif

// A section changed in a file, read back once the libraries are reloaded.
struct LibraryPartSectionToReadBack
{
    UIndex              resultIndex;
    API_LibPartSection  section;
    GS::UniString       typeName;
    GS::UniString       text;
};

// Reads the section back from the loaded library, and returns the failure when it does not have the
// text, else nothing.
static GS::Optional<GS::ObjectState> ReadBackLibraryPartSection (Int32 libInd, const GS::UniString& name, API_LibPartSection section, const GS::UniString& typeName, const GS::UniString& text)
{
    GSHandle updatedHdl = nullptr;
    GS::UniString updatedText;
    GSErrCode err = TAPIR_LibraryPart_GetSection (libInd, &section, &updatedHdl, &updatedText);
    if (updatedHdl != nullptr) {
        BMKillHandle (&updatedHdl);
    }
    if (err != NoError || NormalizeLineEndings (updatedText) != NormalizeLineEndings (text)) {
        return CreateFailedExecutionResult (err != NoError ? err : APIERR_GENERAL, "The '" + typeName + "' section of the library part '" + name + "' does not have the new text after the update.");
    }
    return GS::NoValue;
}

UpdateLibraryPartSectionsCommand::UpdateLibraryPartSectionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UpdateLibraryPartSectionsCommand::GetName () const
{
    return "UpdateLibraryPartSections";
}

GS::Optional<GS::UniString> UpdateLibraryPartSectionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "name": {
                "type": "string",
                "description": "The name of the loaded library part, without the file extension (a trailing '.gsm' is accepted too)."
            },
            "sections": {
                "type": "array",
                "description": "The sections to replace. Each section must already exist in the library part; this command does not add new sections.",
                "items": {
                    "$ref": "#/LibraryPartSectionUpdate"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "name",
            "sections"
        ]
    })";
}

GS::Optional<GS::UniString> UpdateLibraryPartSectionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState UpdateLibraryPartSectionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString name;
    GS::Array<GS::ObjectState> sections;
    if (!parameters.Get ("name", name) || name.IsEmpty () || !parameters.Get ("sections", sections)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'name' or 'sections' parameter.");
    }

    Int32 libInd = 0;
    GS::UniString fileName;
    GSErrCode partErr = FindLibraryPartIndexByName (name, libInd, &fileName);
    GS::UniString partErrorMessage = "No loaded library part with the name '" + name + "'.";
    bool editableInLibrary = true;
    if (partErr == NoError) {
        partErr = IsLibraryPartEditableInLibrary (name, fileName, editableInLibrary, partErrorMessage);
    }

    // The results go into the response after fileChanges.Finish, which may still turn one into a failure.
    GS::Array<GS::ObjectState> results;
    const auto executionResults = [&results] (const GS::ObjectState& result) { results.Push (result); };
#ifdef ServerMainVers_2800
    std::vector<LibraryPartSectionToReadBack> sectionsToReadBack;
    auto libraryManager = ACAPI::Library::GetLibraryManager ();
    LibraryPartFileChanges fileChanges;

    // Changes the section of a part the loaded library does not report editable with ModifyLibraryPart,
    // in the object LibraryPartFileChanges gives (a temporary copy for a part of the embedded library),
    // as SetLibraryPartScripts does, and returns the execution result.
    const auto ChangeSectionInFile = [&] (const API_LibPartSection& section, const GS::UniString& typeName, const GS::UniString& text) -> GS::ObjectState {
        const LibraryPartTextSectionSetter setter = GetLibraryPartTextSectionSetter (section.sectType);
        if (setter == nullptr || section.subIdent != 0) {
            return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "The '" + typeName + "' section of the library part '" + name + "' was not changed: Archicad does not report the part editable in the loaded library (as a part of the embedded library), so it is changed in a file, where only the scripts, the Comment and the Keywords with subIdent 0 can be replaced. Set the author and the license of the Copyright section with SetLibraryPartMetadata.");
        }
        if (libraryManager.IsErr ()) {
            return CreateFailedExecutionResult (libraryManager.UnwrapErr ().kind, "Failed to get the Library Manager.");
        }
        const GS::UniString failedWhat = "setting the '" + typeName + "' section";
        GS::UniString failedText;
        GS::ObjectState result = ModifyLibraryPart (libraryManager, fileName, [&] (ACAPI::Library::GSMObject::Modifier& modifier) -> GSErrCode {
            ACAPI::Result<void> setResult = setter (modifier, text);
            if (setResult.IsErr ()) {
                failedText = setResult.UnwrapErr ().text.c_str ();
                return setResult.UnwrapErr ().kind;
            }
            return NoError;
        }, failedWhat, failedText, fileChanges, results.GetSize ());
        bool success = false;
        if (result.Get ("success", success) && success) {
            sectionsToReadBack.push_back ({ results.GetSize (), section, typeName, text });
        }
        return result;
    };
#endif

    // The section functions modify the project's library, so they run in a command scope, as
    // SetLibraryPartScripts does; undoing it does not restore the library part file.
    ACAPI_CallUndoableCommand ("Update Library Part Sections", [&]() -> GSErrCode {
        for (const GS::ObjectState& sectionOS : sections) {
            if (partErr != NoError) {
                executionResults (CreateFailedExecutionResult (partErr, partErrorMessage));
                continue;
            }

            GS::UniString typeName;
            GS::UniString text;
            API_LibPartSection section = {};
            if (!sectionOS.Get ("type", typeName) || !GetLibraryPartTextSectionType (typeName, section.sectType) || !sectionOS.Get ("text", text)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid or missing 'type' or 'text' parameter."));
                continue;
            }
            Int32 subIdent = 0;
            if (sectionOS.Get ("subIdent", subIdent)) {
                section.subIdent = static_cast<unsigned short> (subIdent);
            }

            // The current section is read first, so the update gets the same section header and
            // the handle Archicad returned for it along with the new text, and a section the part
            // does not have is reported instead of being written.
            GSHandle sectionHdl = nullptr;
            const GS::OnExit handleGuard ([&sectionHdl] () {
                if (sectionHdl != nullptr) {
                    BMKillHandle (&sectionHdl);
                }
            });
            GS::UniString currentText;
            GSErrCode err = TAPIR_LibraryPart_GetSection (libInd, &section, &sectionHdl, &currentText);
#ifdef ServerMainVers_2800
            // A part changed in a file may keep its keywords where the section functions do not find
            // them (a part CreateLibraryPartFromElements made with keywords, #3509); SetKeywords
            // writes them there all the same, and the read-back shows whether it took effect.
            if (err != NoError && !editableInLibrary && section.sectType == API_SectKeywords && section.subIdent == 0) {
                executionResults (ChangeSectionInFile (section, typeName, text));
                continue;
            }
#endif
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "The library part '" + name + "' has no '" + typeName + "' section with this subIdent. Only existing sections are updated."));
                continue;
            }

#ifdef ServerMainVers_2800
            // Before Archicad 28 editableInLibrary stays true: the section functions report such a part.
            if (!editableInLibrary) {
                executionResults (ChangeSectionInFile (section, typeName, text));
                continue;
            }
#endif

            err = TAPIR_LibraryPart_UpdateSection (libInd, &section, sectionHdl, &text);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to update the '" + typeName + "' section of the library part '" + name + "'. A part of a library package or a read-only library cannot be modified."));
                continue;
            }

            // Read back, so a section that Archicad accepted but did not change is not reported
            // as a success.
            GS::Optional<GS::ObjectState> readBackFailure = ReadBackLibraryPartSection (libInd, name, section, typeName, text);
            executionResults (readBackFailure.HasValue () ? readBackFailure.Get () : CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

#ifdef ServerMainVers_2800
    // Puts the changed copy back and reloads the libraries, then reads the sections changed in a file
    // back from the reloaded library, where the part may have another index.
    fileChanges.Finish (results);
    if (!sectionsToReadBack.empty ()) {
        Int32 reloadedLibInd = 0;
        const GSErrCode findErr = FindLibraryPartIndexByName (name, reloadedLibInd);
        for (const LibraryPartSectionToReadBack& readBack : sectionsToReadBack) {
            bool success = false;
            if (!results[readBack.resultIndex].Get ("success", success) || !success) {
                continue;
            }
            if (findErr != NoError) {
                results[readBack.resultIndex] = CreateFailedExecutionResult (findErr, "The library part '" + name + "' is not loaded after the libraries were reloaded, so the '" + readBack.typeName + "' section could not be read back.");
                continue;
            }
            GS::Optional<GS::ObjectState> readBackFailure = readBack.section.sectType == API_SectKeywords && libraryManager.IsOk ()
                ? ReadBackLibraryPartKeywords (*libraryManager, fileName, name, readBack.typeName, readBack.text)
                : ReadBackLibraryPartSection (reloadedLibInd, name, readBack.section, readBack.typeName, readBack.text);
            if (readBackFailure.HasValue ()) {
                results[readBack.resultIndex] = readBackFailure.Get ();
            }
        }
    }
#endif

    GS::ObjectState response;
    response.Add ("executionResults", results);
    return response;
}

// GetLibraryPart2DPrimitives

struct LibraryPart2DPrimitivesContext {
    GS::Array<GS::ObjectState> primitives;
    bool inHatchBorder = false;
};

static thread_local LibraryPart2DPrimitivesContext* tl_libPartPrimsCtx = nullptr;

// Collects the drawing primitives of the 2D symbol. The polygon handling is the one of
// CollectCutFillPolygons in ElementCommands.cpp: par1 is the 1-based coordinate array, par2 the
// 1-based end indices of the subpolygons, and a hatch's polygons arrive between its
// API_PrimCtrl_HatchBorderBegID and API_PrimCtrl_HatchBorderEndID primitives.
static GSErrCode CollectLibraryPart2DPrimitives (const API_PrimElement* primElem,
                                                 const void* par1, const void* par2, const void* /*par3*/)
{
    if (tl_libPartPrimsCtx == nullptr)
        return NoError;

    switch (primElem->header.typeID) {
        case API_PrimCtrl_HatchBorderBegID:
            tl_libPartPrimsCtx->inHatchBorder = true;
            break;
        case API_PrimCtrl_HatchBorderEndID:
            tl_libPartPrimsCtx->inHatchBorder = false;
            break;
        case API_PrimLineID: {
            GS::ObjectState line;
            line.Add ("type", "Line");
            line.Add ("begCoordinate", Create2DCoordinateObjectState (primElem->line.c1));
            line.Add ("endCoordinate", Create2DCoordinateObjectState (primElem->line.c2));
            tl_libPartPrimsCtx->primitives.Push (line);
            break;
        }
        case API_PrimArcID: {
            GS::ObjectState arc;
            arc.Add ("type", "Arc");
            arc.Add ("origin", Create2DCoordinateObjectState (primElem->arc.orig));
            arc.Add ("radius", primElem->arc.r);
            arc.Add ("begAngle", primElem->arc.begAng);
            arc.Add ("endAngle", primElem->arc.endAng);
            arc.Add ("isWhole", primElem->arc.whole);
            tl_libPartPrimsCtx->primitives.Push (arc);
            break;
        }
        case API_PrimPolyID: {
            const Int32 nCoords = primElem->poly.nCoords;
            const auto* coords = static_cast<const API_Coord*> (par1);
            const auto* pends  = static_cast<const Int32*> (par2);
            if (nCoords < 3 || coords == nullptr)
                break;

            GS::Array<GS::Array<API_Coord>> rings;
            Int32 start = 1;
            const Int32 nSubPolys = primElem->poly.nSubPolys;
            for (Int32 sub = 1; sub <= nSubPolys; ++sub) {
                Int32 end = (pends != nullptr) ? pends[sub] : nCoords;
                if (end > nCoords)
                    end = nCoords;
                GS::Array<API_Coord> ring;
                for (Int32 i = start; i <= end; ++i)
                    ring.Push (coords[i]);
                rings.Push (ring);
                start = end + 1;
            }
            if (rings.IsEmpty () || rings[0].GetSize () < 3)
                break;

            GS::ObjectState polygon;
            polygon.Add ("type", "Polygon");
            polygon.Add ("isFill", tl_libPartPrimsCtx->inHatchBorder);
            {
                const auto& outline = polygon.AddList<GS::ObjectState> ("coordinates");
                for (const API_Coord& c : rings[0])
                    outline (Create2DCoordinateObjectState (c));
            }
            if (rings.GetSize () > 1) {
                const auto& holes = polygon.AddList<GS::ObjectState> ("holes");
                for (UIndex h = 1; h < rings.GetSize (); ++h) {
                    if (rings[h].GetSize () < 3)
                        continue;
                    GS::ObjectState hole;
                    const auto& holeCoords = hole.AddList<GS::ObjectState> ("coordinates");
                    for (const API_Coord& c : rings[h])
                        holeCoords (Create2DCoordinateObjectState (c));
                    holes (hole);
                }
            }
            tl_libPartPrimsCtx->primitives.Push (polygon);
            break;
        }
        default:
            break;
    }
    return NoError;
}

GetLibraryPart2DPrimitivesCommand::GetLibraryPart2DPrimitivesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetLibraryPart2DPrimitivesCommand::GetName () const
{
    return "GetLibraryPart2DPrimitives";
}

GS::Optional<GS::UniString> GetLibraryPart2DPrimitivesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "name": {
                "type": "string",
                "description": "The name of the loaded library part, without the file extension (a trailing '.gsm' is accepted too)."
            },
            "elementId": {
                "$ref": "#/ElementId",
                "description": "Optional. A placed instance of the library part whose parameters are used for drawing the symbol. Without it the default parameters of the library part are used."
            },
            "gdlContext": {
                "type": "integer",
                "minimum": -32768,
                "maximum": 32767,
                "description": "Optional. The GDL context the 2D symbol is drawn in, the value of the GLOB_CONTEXT GDL global (2 is the floor plan). Default value is 2."
            }
        },
        "additionalProperties": false,
        "required": [
            "name"
        ]
    })";
}

GS::Optional<GS::UniString> GetLibraryPart2DPrimitivesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "primitives": {
                "type": "array",
                "description": "The lines, arcs and polygons of the 2D symbol, in the order Archicad draws them, in the coordinate system of the library part. Other primitives (texts, hotspots, ...) are not returned.",
                "items": {
                    "$ref": "#/LibraryPart2DPrimitive"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "primitives"
        ]
    })";
}

GS::ObjectState GetLibraryPart2DPrimitivesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString name;
    if (!parameters.Get ("name", name) || name.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'name' parameter.");
    }

    Int32 libInd = 0;
    GSErrCode err = FindLibraryPartIndexByName (name, libInd);
    if (err != NoError) {
        return CreateErrorResponse (err, "No loaded library part with the name '" + name + "'.");
    }

    API_Guid instanceGuid = APINULLGuid;
    const GS::ObjectState* elementId = parameters.Get ("elementId");
    if (elementId != nullptr) {
        instanceGuid = GetGuidFromObjectState (*elementId);
        API_Elem_Head elemHead = {};
        elemHead.guid = instanceGuid;
        if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
            return CreateErrorResponse (APIERR_BADID, "Failed to find the element given in 'elementId'.");
        }
    }

    Int32 gdlContext = 2;
    parameters.Get ("gdlContext", gdlContext);
    if (gdlContext < -32768 || gdlContext > 32767) {
        return CreateErrorResponse (APIERR_BADPARS, "The 'gdlContext' parameter is out of range.");
    }

    LibraryPart2DPrimitivesContext ctx;
    tl_libPartPrimsCtx = &ctx;
    const GS::OnExit ctxGuard ([&] () { tl_libPartPrimsCtx = nullptr; });

    err = TAPIR_LibraryPart_ShapePrims (libInd, instanceGuid, static_cast<short> (gdlContext), CollectLibraryPart2DPrimitives);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the 2D primitives of the library part '" + name + "'.");
    }

    GS::ObjectState response;
    const auto& primitives = response.AddList<GS::ObjectState> ("primitives");
    for (const GS::ObjectState& primitive : ctx.primitives) {
        primitives (primitive);
    }
    return response;
}
