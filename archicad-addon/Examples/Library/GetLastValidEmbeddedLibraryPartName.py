"""Gets the file path of the last valid library part of the embedded library with a given name with GetLastValidEmbeddedLibraryPartName (an error when the embedded library has none of that name)."""
import aclib

aclib.PrintJson (aclib.RunTapirCommand ('GetLastValidEmbeddedLibraryPartName', {'name': 'Chair 01'}))
