#include "LibraryPartEditing.hpp"
#include "MigrationHelper.hpp"

bool HasGsmExtension (const GS::UniString& name)
{
    GS::UniString lowerName = name;
    lowerName.SetToLowerCase ();
    return lowerName.EndsWith (".gsm");
}

// The index of the first loaded library part whose file name or document name is name, or name + ".gsm"
// when name has no extension; 0 when there is none. FindLibraryParts and GetAvailableLibraryParts list both
// names, and a search by either one alone misses parts whose names differ (e.g. "AUDIT_V16" and "AUDIT_V16.gsm").
Int32 FindLibPartIndexByFileOrDocumentName (const GS::UniString& name)
{
    Int32 partCount = 0;
    if (name.IsEmpty () || ACAPI_LibraryPart_GetNum (&partCount) != NoError) {
        return 0;
    }

    const GS::UniString nameWithExtension = HasGsmExtension (name) ? name : name + ".gsm";
    Int32 foundIndex = 0;
    for (Int32 i = 1; i <= partCount && foundIndex == 0; ++i) {
        API_LibPart part = {};
        part.index = i;
        if (ACAPI_LibraryPart_Get (&part) != NoError) {
            // part.location is not allocated on failure.
            continue;
        }
        const GS::UniString fileName (part.file_UName);
        const GS::UniString documentName (part.docu_UName);
        if (fileName == name || documentName == name || fileName == nameWithExtension || documentName == nameWithExtension) {
            foundIndex = i;
        }
        delete part.location;
        part.location = nullptr;
    }
    return foundIndex;
}

GSErrCode SearchLibPartByFileOrDocumentName (const GS::UniString& name, API_LibPart& libPart)
{
    libPart = {};
    GS::ucscpy (libPart.docu_UName, name.ToUStr (0, GS::Min (name.GetLength (), (USize) API_UniLongNameLen - 1)).Get ());
    GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, false);
    if (err != NoError) {
        // The search only knows the document name; the file name, and either one with or without ".gsm",
        // are found among the loaded library parts.
        const Int32 foundIndex = FindLibPartIndexByFileOrDocumentName (name);
        if (foundIndex > 0) {
            delete libPart.location;
            libPart = {};
            libPart.index = foundIndex;
            err = ACAPI_LibraryPart_Get (&libPart);
        }
    }
    delete libPart.location;
    libPart.location = nullptr;
    return err;
}

#ifdef ServerMainVers_2800
#include "File.hpp"
#include "FileSystem.hpp"
#include "GSGuid.hpp"

#include <string>
#include <functional>

using ACAPI::Library::GSMObject;
using ACAPI::Library::LibPart;
using ACAPI::Library::LibraryManager;

// Whether libPart is in a library of the local (or network) file system that Archicad loads as a
// plain folder: not the embedded library, not a library package, not a BIMcloud or built-in library.
// The file of such a part is the file itself; the others are copies Archicad manages (the embedded
// library's extracted folder, a package's or a BIMcloud library's cache), never written directly.
static bool IsLibraryPartInLocalFolderLibrary (const LibraryManager& libraryManager, const LibPart& libPart)
{
    auto library = libraryManager.GetLibraryOfLibPart (libPart);
    if (library.IsErr ()) {
        return false;
    }
    auto isLocal = library->IsLocal ();
    auto isEmbedded = library->IsEmbedded ();
    auto isPackage = library->IsPackage ();
    auto isServer = library->IsServer ();
    auto isBuiltIn = library->IsBuiltIn ();
    if (isLocal.IsErr () || isEmbedded.IsErr () || isPackage.IsErr () || isServer.IsErr () || isBuiltIn.IsErr ()) {
        return false;
    }
    return isLocal.Unwrap () && !isEmbedded.Unwrap () && !isPackage.Unwrap () && !isServer.Unwrap () && !isBuiltIn.Unwrap ();
}

static bool IsLibraryPartInEmbeddedLibrary (const LibraryManager& libraryManager, const LibPart& libPart)
{
    auto library = libraryManager.GetLibraryOfLibPart (libPart);
    if (library.IsErr ()) {
        return false;
    }
    auto isEmbedded = library->IsEmbedded ();
    return !isEmbedded.IsErr () && isEmbedded.Unwrap ();
}

// Whether the file at location and its folder can be written. GSMObject::IsEditable is true for any
// object loaded from the file system, and GSMObject::Modify does not report a failed write of the file
// (ModifyScope's FinalizeModification returns nothing), so a read-only file or folder would answer
// success and change nothing. The file is opened for writing without writing anything, and a probe file
// is created in the folder and deleted again.
static bool IsFileAndItsFolderWritable (const IO::Location& location)
{
    {
        IO::File file (location, IO::File::Fail);
        if (file.GetStatus () != NoError || file.Open (IO::File::ReadWriteMode) != NoError) {
            return false;
        }
        file.Close ();
    }

    IO::Location probeLocation = location;
    if (probeLocation.DeleteLastLocalName () != NoError ||
        probeLocation.AppendToLocal (IO::Name (".TapirWriteCheck_" + GS::Guid (GS::Guid::GenerateGuid).ToUniString () + ".tmp")) != NoError) {
        return false;
    }
    bool writable = false;
    {
        IO::File probe (probeLocation, IO::File::Create);
        writable = probe.GetStatus () == NoError && probe.Open (IO::File::WriteEmptyMode) == NoError;
        probe.Close ();
    }
    bool exists = false;
    if (IO::fileSystem.Contains (probeLocation, &exists) == NoError && exists) {
        IO::fileSystem.Delete (probeLocation);
    }
    return writable;
}

static ACAPI::Result<GSMObject> GSMObjectError (GSErrCode errorCode, const std::string& text)
{
    return { ACAPI::Error (errorCode, text), ACAPI_GetToken () };
}

LibraryPartFileChanges::~LibraryPartFileChanges ()
{
    if (temporaryFolder.has_value ()) {
        IO::fileSystem.Delete (*temporaryFolder);
    }
}

std::optional<size_t> LibraryPartFileChanges::FindFile (const IO::Location& partLocation) const
{
    for (size_t index = 0; index < files.size (); ++index) {
        if (files[index].partLocation == partLocation) {
            return index;
        }
    }
    return std::nullopt;
}

ACAPI::Result<GSMObject> LibraryPartFileChanges::GetGSMObjectToModify (const LibraryManager& libraryManager, const LibPart& libPart, FileIndex& fileIndex)
{
    fileIndex.reset ();
    auto gsmObject = libraryManager.GetGSMObjectOfLibPart (libPart);
    if (gsmObject.IsErr () || gsmObject->IsEditable ()) {
        return gsmObject;
    }

    auto location = libPart.GetLocation ();
    if (location.IsErr ()) {
        return gsmObject;
    }
    const IO::Location partLocation = location.Unwrap ();

    if (IsLibraryPartInEmbeddedLibrary (libraryManager, libPart)) {
        return GetTemporaryCopyToModify (libraryManager, gsmObject.Unwrap (), partLocation, fileIndex);
    }

    // A read-only file or folder is refused here: the library's object, which is not editable, is
    // returned, so the caller gives the "not editable" error instead of a success that wrote nothing.
    if (!IsLibraryPartInLocalFolderLibrary (libraryManager, libPart) || !IsFileAndItsFolderWritable (partLocation)) {
        return gsmObject;
    }
    auto fileObject = libraryManager.LoadGSMObjectFromFile (partLocation);
    if (fileObject.IsErr () || !fileObject->IsEditable ()) {
        return gsmObject;
    }
    fileIndex = FindFile (partLocation);
    if (!fileIndex.has_value ()) {
        files.push_back ({ partLocation, false, IO::Location (), {} });
        fileIndex = files.size () - 1;
    }
    return fileObject;
}

// The copy is <temporary folder>/Tapir/LibraryPartCopies/<new GUID>/<number of the copy>/<file name of
// the part>: a folder of its own for each copy, so it keeps the file name it replaces.
ACAPI::Result<GSMObject> LibraryPartFileChanges::GetTemporaryCopyToModify (const LibraryManager& libraryManager, GSMObject& libraryObject, const IO::Location& partLocation, FileIndex& fileIndex)
{
    std::optional<size_t> index = FindFile (partLocation);
    if (!index.has_value ()) {
        if (!temporaryFolder.has_value ()) {
            IO::Location folder;
            GSErrCode err = IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &folder);
            if (err == NoError) {
                GS::Guid guid;
                guid.Generate ();
                folder.AppendToLocal (IO::Name ("Tapir"));
                folder.AppendToLocal (IO::Name ("LibraryPartCopies"));
                folder.AppendToLocal (IO::Name (guid.ToUniString ()));
                err = IO::fileSystem.CreateFolderTree (folder);
            }
            if (err != NoError) {
                return GSMObjectError (err, "Failed to make a temporary folder for a copy of the part of the embedded library.");
            }
            temporaryFolder = folder;
        }

        IO::Location copyLocation = *temporaryFolder;
        copyLocation.AppendToLocal (IO::Name (GS::UniString::Printf ("%u", static_cast<unsigned int> (files.size ()))));
        IO::Name fileName;
        GSErrCode err = partLocation.GetLastLocalName (&fileName);
        if (err == NoError) {
            err = IO::fileSystem.CreateFolder (copyLocation);
        }
        if (err != NoError) {
            return GSMObjectError (err, "Failed to make a temporary folder for a copy of the part of the embedded library.");
        }
        copyLocation.AppendToLocal (fileName);

        ACAPI::Result<void> copyResult = libraryObject.CopyTo (copyLocation, GSMObject::CopyMethod::KeepMainGuid);
        if (copyResult.IsErr ()) {
            return GSMObjectError (copyResult.UnwrapErr ().kind, "Failed to copy the part of the embedded library into a temporary folder: " + copyResult.UnwrapErr ().text);
        }
        files.push_back ({ partLocation, true, copyLocation, {} });
        index = files.size () - 1;
    }

    auto copyObject = libraryManager.LoadGSMObjectFromFile (files[*index].temporaryCopyLocation);
    if (copyObject.IsErr ()) {
        return GSMObjectError (copyObject.UnwrapErr ().kind, "Failed to load the temporary copy of the part of the embedded library: " + copyObject.UnwrapErr ().text);
    }
    if (!copyObject->IsEditable ()) {
        return GSMObjectError (APIERR_GENERAL, "The temporary copy of the part of the embedded library is not editable.");
    }
    fileIndex = index;
    return copyObject;
}

void LibraryPartFileChanges::Changed (const FileIndex& fileIndex, UIndex resultIndex)
{
    if (fileIndex.has_value ()) {
        files[*fileIndex].changedResults.push_back (resultIndex);
    }
}

void LibraryPartFileChanges::Finish (GS::Array<GS::ObjectState>& executionResults)
{
    bool changedAFile = false;
    for (const File& file : files) {
        if (file.changedResults.empty ()) {
            continue;
        }
        if (file.isTemporaryCopy) {
            IO::Location libraryFolder = file.partLocation;
            GS::Array<IO::Location> filesToCopy;
            filesToCopy.Push (file.temporaryCopyLocation);
            const bool overwriteIfExists = true;
            GSErrCode err = libraryFolder.DeleteLastLocalName ();
            if (err == NoError) {
                err = ACAPI_LibraryManagement_CopyFilesIntoLibrary (&libraryFolder, &filesToCopy, &overwriteIfExists);
            }
            if (err != NoError) {
                for (UIndex resultIndex : file.changedResults) {
                    if (resultIndex < executionResults.GetSize ()) {
                        executionResults[resultIndex] = CreateFailedExecutionResult (err, "The library part was changed in a temporary copy, but the copy could not be put back into the embedded library (ACAPI_LibraryManagement_CopyFilesIntoLibrary), so the part is unchanged. In a Teamwork project, reserve the embedded library first.");
                    }
                }
                continue;
            }
        }
        changedAFile = true;
    }

    if (changedAFile) {
        ACAPI_ProjectOperation_ReloadLibraries ();
    }
}

void LibraryPartFileChanges::Finish (GS::ObjectState& executionResult)
{
    GS::Array<GS::ObjectState> executionResults;
    executionResults.Push (executionResult);
    Finish (executionResults);
    executionResult = executionResults[0];
}

const LibraryPartScriptSection libraryPartScriptSections[LibraryPartScriptSectionCount] = {
    { "master",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.SetMasterScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.DeleteMasterScript (); } },
    { "parameter",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.SetParameterScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.DeleteParameterScript (); } },
    { "2d",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.Set2DScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.Delete2DScript (); } },
    { "3d",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.Set3DScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.Delete3DScript (); } },
    { "properties",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.SetPropertiesScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.DeletePropertiesScript (); } },
    { "interface",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.SetInterfaceScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.DeleteInterfaceScript (); } },
    { "forwardMigration",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.SetForwardMigrationScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.DeleteForwardMigrationScript (); } },
    { "backwardMigration",
        [] (GSMObject::Modifier& modifier, const GS::UniString& script) { return modifier.SetBackwardMigrationScript (script); },
        [] (GSMObject::Modifier& modifier) { return modifier.DeleteBackwardMigrationScript (); } }
};

GS::UniString GetResultErrorText (const ACAPI::Error& error)
{
    GS::UniString text (error.text.c_str ());
    return text.IsEmpty () ? GS::UniString () : " (" + text + ")";
}

const LibraryPartScriptSection* FindLibraryPartScriptSection (const GS::UniString& key)
{
    for (const LibraryPartScriptSection& section : libraryPartScriptSections) {
        if (key == GS::UniString (section.key)) {
            return &section;
        }
    }
    return nullptr;
}

// The loaded library part with the file name name. GetLibPartByName needs the file extension; a name
// without it (the library part name GetGDLParametersOfLibraryParts takes) is also found as name + ".gsm",
// and name is then set to that file name. Failing that, a part whose file name or document name is name
// (with or without ".gsm") is found among the loaded parts, as GetLibraryPartPictures does.
ACAPI::Result<LibPart> GetLibPartByFileName (const LibraryManager& libraryManager, GS::UniString& name)
{
    auto libPart = libraryManager.GetLibPartByName (name);
    if (libPart.IsErr () && !HasGsmExtension (name)) {
        const GS::UniString fileName = name + ".gsm";
        auto libPartWithExtension = libraryManager.GetLibPartByName (fileName);
        if (!libPartWithExtension.IsErr ()) {
            name = fileName;
            return libPartWithExtension;
        }
    }
    if (libPart.IsErr ()) {
        const Int32 foundIndex = FindLibPartIndexByFileOrDocumentName (name);
        if (foundIndex > 0) {
            return libraryManager.GetLibPartByLibInd (foundIndex);
        }
    }
    return libPart;
}

// GetLibPartByFileName for a name the caller keeps as given.
ACAPI::Result<LibPart> GetLibPartByAnyName (const LibraryManager& libraryManager, const GS::UniString& name)
{
    GS::UniString foundName = name;
    return GetLibPartByFileName (libraryManager, foundName);
}

const char* const NotEditableLibraryPartHint = " Archicad only lets a library part loaded from a writable file be modified: a part of the embedded library, or of a local library folder whose file is writable. A part of a library package (.lcf), a BIMcloud, built-in or read-only library or a file that is not writable is not editable: copy it with CopyLibraryParts under a new name into the embedded library or a local library folder (targetFolder) and modify the copy. When a part of the same name is in more than one library, the one Archicad finds by that name is the one modified.";

GS::ObjectState ModifyLibraryPart (
    ACAPI::Result<LibraryManager>& libraryManager,
    const GS::UniString& givenName,
    const std::function<GSErrCode (GSMObject::Modifier&)>& modify,
    const GS::UniString& failedWhat,
    const GS::UniString& failedText,
    LibraryPartFileChanges& fileChanges,
    UIndex resultIndex)
{
    GS::UniString name = givenName;
    auto libPart = GetLibPartByFileName (*libraryManager, name);
    if (libPart.IsErr ()) {
        return CreateFailedExecutionResult (libPart.UnwrapErr ().kind, "No loaded library part with the name '" + name + "'. Use the fileName returned by GetAvailableLibraryParts.");
    }

    LibraryPartFileChanges::FileIndex fileIndex;
    auto gsmObject = fileChanges.GetGSMObjectToModify (libraryManager.Unwrap (), libPart.Unwrap (), fileIndex);
    if (gsmObject.IsErr ()) {
        return CreateFailedExecutionResult (gsmObject.UnwrapErr ().kind, "Failed to get the GSM object of the library part '" + name + "'" + GetResultErrorText (gsmObject.UnwrapErr ()) + ".");
    }

    if (!gsmObject->IsEditable ()) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "The library part '" + name + "' is not editable, nothing was changed." + NotEditableLibraryPartHint);
    }

    ACAPI::Result<void> modifyResult = gsmObject->Modify (modify);
    if (!modifyResult.IsErr ()) {
        fileChanges.Changed (fileIndex, resultIndex);
        return CreateSuccessfulExecutionResult ();
    }

    GS::UniString errorMessage = "Failed to modify the library part '" + name + "'";
    GS::UniString errorText = modifyResult.UnwrapErr ().text.c_str ();
    if (!failedWhat.IsEmpty ()) {
        errorMessage += ": " + failedWhat + " failed";
        errorText = failedText;
    }
    if (!errorText.IsEmpty ()) {
        errorMessage += " (" + errorText + ")";
    }
    errorMessage += ".";
    return CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, errorMessage);
}
#endif
