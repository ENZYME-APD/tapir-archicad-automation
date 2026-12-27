"""Sets the project's local libraries with SetLibraries: the current ones plus an empty temporary folder.

The list GetLibraries returned is set back at the end as it is: SetLibraries skips the libraries in it that
are not local, as built-in, embedded, server and web libraries are not touched.
"""
import tempfile

import aclib

libraries = aclib.RunTapirCommand ('GetLibraries')['libraries']
originalLocalLibraries = [{'path': library['path']} for library in libraries if library['type'] == 'LocalLibrary']

with tempfile.TemporaryDirectory () as libraryFolder:
    aclib.PrintJson (aclib.RunTapirCommand ('SetLibraries', {'libraries': originalLocalLibraries + [{'path': libraryFolder}]}))
    aclib.PrintJson (aclib.RunTapirCommand ('SetLibraries', {'libraries': libraries}))
