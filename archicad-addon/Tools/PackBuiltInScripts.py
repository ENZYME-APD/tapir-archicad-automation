"""Packs the built-in scripts (builtin-scripts/ of the repository) into one file, which the add-on carries as the
'FILE' resource ID_BUILTIN_SCRIPTS_FILE (Sources/RFIX/AddOnFix.grc). The palette writes the files out to the Tapir
temporary folder from it, so the built-in scripts need no download from GitHub: they are the ones of the add-on's
own release, and come with its updates.

CompileResources.py calls Pack while it compiles the resources; run on its own, this writes the file:

    python PackBuiltInScripts.py <builtin-scripts folder> <output file>

The format, which Sources/BuiltInScriptsBundle.cpp reads:

    tapir-built-in-scripts 1 <SHA-256 of everything after this line, 64 lowercase hex digits>\\n
    file <size in bytes> <path in the repository, '/' separated>\\n<the file's bytes>\\n
    ... one such entry per file, by path

The paths are the files' paths in the repository (builtin-scripts/<path in the folder>), where the palette used to
download them to, so a script finds the files next to it as before. Python's caches (__pycache__, *.pyc) and files
and folders whose name starts with '.' are left out.
"""

import hashlib
import sys
from pathlib import Path

FORMAT_LINE = b'tapir-built-in-scripts 1 '
FOLDER_IN_REPOSITORY = 'builtin-scripts'


def IsPacked (relativePath: Path) -> bool:
    for part in relativePath.parts:
        if part.startswith ('.') or part == '__pycache__':
            return False
    return relativePath.suffix.lower () != '.pyc'


def CollectFiles (folder: Path):
    """The files to pack: (path in the repository, bytes), by path."""
    files = []
    for path in folder.rglob ('*'):
        if not path.is_file ():
            continue
        relativePath = path.relative_to (folder)
        if not IsPacked (relativePath):
            continue
        files.append ((FOLDER_IN_REPOSITORY + '/' + relativePath.as_posix (), path.read_bytes ()))
    files.sort (key = lambda file: file[0])
    return files


def PackFiles (files) -> bytes:
    """The pack of (path, bytes) pairs, in their order. The add-on's languages (CompileResources.py,
    CompileLanguageModules) are packed in the same format."""
    body = bytearray ()
    for repositoryPath, content in files:
        if '\n' in repositoryPath or '\r' in repositoryPath:
            raise ValueError (f'A file name with a line break cannot be packed: {repositoryPath!r}')
        body += b'file ' + str (len (content)).encode ('ascii') + b' ' + repositoryPath.encode ('utf-8') + b'\n'
        body += content + b'\n'
    return FORMAT_LINE + hashlib.sha256 (body).hexdigest ().encode ('ascii') + b'\n' + bytes (body)


def Pack (folder: Path) -> bytes:
    return PackFiles (CollectFiles (folder))


def WritePackOfFiles (files, outputPath: Path) -> None:
    """Writes the pack of (path, bytes) pairs, leaving the file (and its date) as it is when it has not changed."""
    packed = PackFiles (files)
    if outputPath.exists () and outputPath.read_bytes () == packed:
        return
    outputPath.parent.mkdir (parents = True, exist_ok = True)
    outputPath.write_bytes (packed)


def WritePack (folder: Path, outputPath: Path) -> None:
    """Writes the pack, leaving the file (and its date) as it is when it has not changed."""
    packed = Pack (folder)
    if outputPath.exists () and outputPath.read_bytes () == packed:
        return
    outputPath.parent.mkdir (parents = True, exist_ok = True)
    outputPath.write_bytes (packed)


def Main (argv) -> int:
    if len (argv) != 3:
        print (__doc__)
        return 2
    WritePack (Path (argv[1]), Path (argv[2]))
    return 0


if __name__ == '__main__':
    sys.exit (Main (sys.argv))
