import os
import sys
import json
import codecs
import re

def ReplaceRegexInFile (filePath, oldRegex, newRegex):
    fileContent = None
    with codecs.open (filePath, 'r', 'utf-8') as fileObject:
        fileContent = fileObject.read ()
    if len (re.findall (oldRegex, fileContent)) != 1:
        return False
    fileContent = re.sub (oldRegex, newRegex, fileContent)
    with codecs.open (filePath, 'w', 'utf-8') as fileObject:
        fileObject.write (fileContent)
    return True

VERSION_PATTERN = r'[0-9]+\.[0-9]+\.[0-9]+'


def ReplaceRules (rootPath, version, versionPattern = VERSION_PATTERN):
    """The files the version lives in, each with the regex that finds it there and the one that writes it.

    A caller that only wants to know what the rules are - tools/tests/test_update_version.py, which
    checks they still match - gets them from here, so they are written once."""
    return [
        {
            'filePath' : os.path.join (rootPath, 'archicad-addon', 'Sources', 'AddOnVersion.hpp'),
            'oldRegex' : r'#define ADDON_VERSION "{0}"'.format (versionPattern),
            'newRegex' : r'#define ADDON_VERSION "{0}"'.format (version)
        },
        {
            'filePath' : os.path.join (rootPath, 'grasshopper-plugin', 'TapirGrasshopperPlugin', 'TapirGrasshopperPlugin.csproj'),
            'oldRegex' : r'<Version>{0}</Version>'.format (versionPattern),
            'newRegex' : r'<Version>{0}</Version>'.format (version)
        },
        {
            'filePath' : os.path.join (rootPath, 'grasshopper-plugin', 'TapirGrasshopperPlugin', 'TapirGrasshopperPluginInfo.cs'),
            'oldRegex' : r'AssemblyVersion\s*\=\>\s*"{0}"'.format (versionPattern),
            'newRegex' : r'AssemblyVersion => "{0}"'.format (version)
        },
        {
            'filePath' : os.path.join (rootPath, 'grasshopper-plugin', 'YakPackage', 'manifest.yml'),
            'oldRegex' : r'version: {0}'.format (versionPattern),
            'newRegex' : r'version: {0}'.format (version)
        }
    ]


# A command's registration in AddOnMain.cpp: RegisterCommand<Class> (group, "version", ...).
REGISTRATION = re.compile (r'(RegisterCommand<\s*(\w+)\s*>\s*\(\s*\w+\s*,\s*)"(' + VERSION_PATTERN + r')"')
ADDON_MAIN = 'archicad-addon/Sources/AddOnMain.cpp'


def SetIntroducedVersions (source, previousSource, version):
    """Gives every command that previousSource (AddOnMain.cpp of the previous release) does not register
    the version being released, and returns the new source with the (class, old version) pairs it changed.

    A command is introduced in the first release that contains it. It is registered with the version main
    carries when it is written, but that version may never ship: a minor or major release ships main's
    next patch version under another number, and a pull request written before the release and merged
    after it still carries the skipped one. That is how CreateMeshes and five revision commands came to
    say 1.1.9, which was never released. So every release sets the version of its new commands, whatever
    they were registered with, and leaves the commands of earlier releases alone.

    A command is known by its class name, so a class renamed since the previous release counts as new;
    the release lists what it changed in its summary."""
    shipped = set (match.group (2) for match in REGISTRATION.finditer (previousSource))
    changed = []

    def Replace (match):
        if match.group (2) in shipped or match.group (3) == version:
            return match.group (0)
        changed.append ((match.group (2), match.group (3)))
        return match.group (1) + '"' + version + '"'

    return REGISTRATION.sub (Replace, source), changed


def SetIntroducedVersionsInRepository (rootPath, version, previousTag):
    """SetIntroducedVersions on AddOnMain.cpp of the working tree, with the previous release's copy read
    from git at previousTag. Prints what it changed; returns 0, or 1 when that copy cannot be read."""
    import subprocess
    result = subprocess.run (['git', 'show', previousTag + ':' + ADDON_MAIN], cwd = rootPath,
                             capture_output = True, text = True, encoding = 'utf-8')
    if result.returncode != 0:
        print ('ERROR: could not read {} at {}: {}'.format (ADDON_MAIN, previousTag, result.stderr.strip ()))
        return 1
    path = os.path.join (rootPath, ADDON_MAIN)
    with codecs.open (path, 'r', 'utf-8') as fileObject:
        source = fileObject.read ()
    source, changed = SetIntroducedVersions (source, result.stdout, version)
    if changed:
        with codecs.open (path, 'w', 'utf-8') as fileObject:
            fileObject.write (source)
    for className, oldVersion in changed:
        print ('{} is new since {}: introduced in {} (was registered with {}).'.format (className, previousTag, version, oldVersion))
    print ('{} command(s) new since {} now say {}.'.format (len (changed), previousTag, version))
    return 0


def Main ():
    """Without arguments: writes the version of tools/package_info.json into the files it lives in.

    --introduced-in <version> <previous release tag>: sets the version of the commands new since that
    tag (SetIntroducedVersions); the weekly release runs it for every release."""
    if len (sys.argv) > 1:
        if len (sys.argv) != 4 or sys.argv[1] != '--introduced-in' or not re.fullmatch (VERSION_PATTERN, sys.argv[2]):
            print ('usage: update_version.py [--introduced-in <version> <previous release tag>]')
            return 2
        rootPath = os.path.dirname (os.path.dirname (os.path.abspath (__file__)))
        return SetIntroducedVersionsInRepository (rootPath, sys.argv[2], sys.argv[3])

    currentPath = os.path.dirname (os.path.abspath (__file__))
    rootPath = os.path.dirname (currentPath)
    os.chdir (rootPath)
    
    packageInfoJsonPath = os.path.join (currentPath, 'package_info.json')
    packageInfoJson = None
    with codecs.open (packageInfoJsonPath, 'r', 'utf-8') as packageInfoJsonFile:
        packageInfoJson = json.load (packageInfoJsonFile)
    
    version = packageInfoJson['version']
    replaceRules = ReplaceRules (rootPath, version)

    for replaceRule in replaceRules:
        filePath = replaceRule['filePath']
        oldRegex = replaceRule['oldRegex']
        newRegex = replaceRule['newRegex']
        if not os.path.exists (filePath):
            print ('ERROR: file does not exist: ' + filePath)
            return 1
        if not ReplaceRegexInFile (filePath, oldRegex, newRegex):
            print ('ERROR: version not found in file: ' + filePath)
            return 1
    
    return 0


if __name__ == '__main__':
    sys.exit (Main ())
