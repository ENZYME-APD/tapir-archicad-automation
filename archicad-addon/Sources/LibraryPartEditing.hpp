#pragma once

#include "CommandBase.hpp"

// Whether name ends with ".gsm", in any case.
bool HasGsmExtension (const GS::UniString& name);

// The index of the first loaded library part whose file name or document name is name, or name + ".gsm"
// when name has no extension; 0 when there is none.
Int32 FindLibPartIndexByFileOrDocumentName (const GS::UniString& name);

#ifdef ServerMainVers_2800
#include "ACAPI/Result.hpp"
#include "ACAPI/Library/LibraryManager.hpp"
#include "ACAPI/Library/Library.hpp"
#include "ACAPI/Library/LibPart.hpp"
#include "ACAPI/Library/GSMObject.hpp"
#include "Location.hpp"

#include <functional>
#include <optional>
#include <vector>

// The library parts one call of a Set command changes in a file instead of in the loaded library, and
// what has to follow once its undoable command has ended.
//
// GetGSMObjectOfLibPart gives the object of the loaded library, which Archicad does not always report
// editable, and GSMObject.hpp says that only GSM objects loaded from file can be modified. So when the
// library's object is not editable, GetGSMObjectToModify loads one from a file:
// - A part of a local folder library (in a saved project Archicad reports even a part of a local library
//   folder written by Archicad itself not editable, #2776) is loaded from its own file. Modifying the
//   object writes that file, so a part whose file or folder is read-only is not loaded from it: the
//   library's object is returned, and the caller refuses it as not editable.
// - A part of the embedded library (in a saved project the embedded library is not a folder of files:
//   its Emb_<n> location is an empty file, so Archicad reports none of its parts editable) is copied with
//   GSMObject::CopyTo, keeping its main GUID so the elements placed from it keep it, into a temporary
//   folder, and loaded from the copy. Every change of the same part in one call is made in that copy.
//   Finish deletes the old item (ACAPI_LibraryManagement_DeleteEmbeddedLibItem) and adds the copy into its
//   folder with ACAPI_LibraryManagement_CopyFilesIntoLibrary, the way the DevKit's LibraryManagement_Test
//   example puts the objects it makes in a temporary folder into the embedded library. An overwrite of the
//   item in place is not saved in the project file (#4010). The file in the embedded library is never
//   written directly.
// The loaded library keeps the old part until Finish reloads the libraries.
class LibraryPartFileChanges
{
public:
    // The file an object of GetGSMObjectToModify was loaded from, for Changed; empty for the object of
    // the loaded library.
    using FileIndex = std::optional<size_t>;

    LibraryPartFileChanges () = default;
    LibraryPartFileChanges (const LibraryPartFileChanges&) = delete;
    LibraryPartFileChanges& operator= (const LibraryPartFileChanges&) = delete;

    // Deletes the temporary copies, so declare it before the GSM objects it gives.
    ~LibraryPartFileChanges ();

    // The GSM object of libPart to modify, and in fileIndex the file it was loaded from. When the
    // library's object is not editable and no file can stand in for it, that object is returned, and the
    // caller refuses it as not editable. An error is returned when the temporary copy of an embedded part
    // cannot be made or loaded.
    ACAPI::Result<ACAPI::Library::GSMObject> GetGSMObjectToModify (const ACAPI::Library::LibraryManager& libraryManager, const ACAPI::Library::LibPart& libPart, FileIndex& fileIndex);

    // Records that the object loaded from fileIndex was modified, for the execution result at resultIndex.
    // Does nothing for the object of the loaded library.
    void Changed (const FileIndex& fileIndex, UIndex resultIndex);

    // Call once, after the undoable command. Puts each changed temporary copy back into the embedded
    // library; the execution results of the changes made in a copy that cannot be put back become
    // failures. Then reloads the libraries when a part was changed in a file, so the loaded library reads it.
    void Finish (GS::Array<GS::ObjectState>& executionResults);

    // Finish for a command with a single execution result, the one Changed was given index 0 for.
    void Finish (GS::ObjectState& executionResult);

private:
    struct File {
        IO::Location        partLocation;           // the file of the part in its library
        bool                isTemporaryCopy;        // a copy of a part of the embedded library, else the part's own file
        IO::Location        temporaryCopyLocation;  // the copy, named as the part's file
        std::vector<UIndex> changedResults;         // the execution results of the changes made in this file
    };

    std::optional<size_t> FindFile (const IO::Location& partLocation) const;
    ACAPI::Result<ACAPI::Library::GSMObject> GetTemporaryCopyToModify (const ACAPI::Library::LibraryManager& libraryManager, ACAPI::Library::GSMObject& libraryObject, const IO::Location& partLocation, FileIndex& fileIndex);

    std::vector<File> files;
    std::optional<IO::Location> temporaryFolder;  // made for the first temporary copy, deleted with the object
};

// A script of a GSM object, by its key in SetLibraryPartScripts, with the Modifier functions that set
// and delete it.
struct LibraryPartScriptSection
{
    const char* key;
    std::function<ACAPI::Result<void> (ACAPI::Library::GSMObject::Modifier&, const GS::UniString&)> set;
    std::function<ACAPI::Result<void> (ACAPI::Library::GSMObject::Modifier&)> remove;
};

constexpr size_t LibraryPartScriptSectionCount = 8;
extern const LibraryPartScriptSection libraryPartScriptSections[LibraryPartScriptSectionCount];

// The script with the key, or nullptr.
const LibraryPartScriptSection* FindLibraryPartScriptSection (const GS::UniString& key);

// " (<text of the error>)", or empty when the error has no text.
GS::UniString GetResultErrorText (const ACAPI::Error& error);

// Whether a GSMObject read failed because the file of the library part has no such section (Archicad
// answers "The .gsm file doesn't contain ..." with APIERR_NOLIB or APIERR_NOLIBSECT, measured in
// Archicad 29 and 30).
bool IsMissingLibraryPartSectionError (const ACAPI::Error& error);

// The loaded library part with the file name name. GetLibPartByName needs the file extension; a name
// without it (the library part name GetGDLParametersOfLibraryParts takes) is also found as name + ".gsm",
// and name is then set to that file name. Failing that, a part whose file name or document name is name
// (with or without ".gsm") is found among the loaded parts, as GetLibraryPartPictures does.
ACAPI::Result<ACAPI::Library::LibPart> GetLibPartByFileName (const ACAPI::Library::LibraryManager& libraryManager, GS::UniString& name);

// GetLibPartByFileName for a name the caller keeps as given.
ACAPI::Result<ACAPI::Library::LibPart> GetLibPartByAnyName (const ACAPI::Library::LibraryManager& libraryManager, const GS::UniString& name);

// The DevKit (GSMObject::IsEditable) only says a part is editable when it is loaded from a writable
// file on the file system, so the reasons below are the ones that rule that out. A part of a local
// library folder is modified in its own file and a part of the embedded library in a temporary copy
// (LibraryPartFileChanges), so they are only refused when that file cannot be loaded or written.
extern const char* const NotEditableLibraryPartHint;

// Runs modify on the GSM object of the loaded library part called name, and returns the execution result,
// which the caller puts at resultIndex of its results. A part that is not editable is refused. When modify
// fails, it sets failedWhat (e.g. "setting the '3d' script") and failedText (the error text of the failed
// call), which go into the error message. A part changed in a file is recorded in fileChanges, which the
// caller finishes after its undoable command.
GS::ObjectState ModifyLibraryPart (
    ACAPI::Result<ACAPI::Library::LibraryManager>& libraryManager,
    const GS::UniString& givenName,
    const std::function<GSErrCode (ACAPI::Library::GSMObject::Modifier&)>& modify,
    const GS::UniString& failedWhat,
    const GS::UniString& failedText,
    LibraryPartFileChanges& fileChanges,
    UIndex resultIndex);
#endif
