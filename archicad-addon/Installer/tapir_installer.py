"""Tapir Add-On Installer.

Detects the installed Archicad versions and downloads the matching Tapir Add-On
from the latest GitHub release. By default it installs for the user who runs
it, with no administrator rights: it copies the add-on into the user's own
folder and adds it to Archicad's add-on list (the list of the Add-On Manager).
Installed for all users of the computer, it places the add-on into the Add-Ons
folder of each Archicad installation, which needs administrator rights.
Either way, Archicad loads it on its next start.

In update mode (--addOnFile) it replaces one given Tapir Add-On instead, and
quits and restarts the Archicad that runs it: the Add-On's auto-update starts
the installer this way.

Works on Windows and macOS. Uses only the Python standard library, so it can be
run directly with any Python 3 or packaged into a standalone executable with
PyInstaller (see the release workflow).
"""

import argparse
import codecs
import contextlib
import http.client
import json
import os
import pathlib
import platform
import plistlib
import re
import shlex
import shutil
import socket
import ssl
import subprocess
import sys
import tempfile
import threading
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request

try:
    import winreg
except ImportError:  # not Windows: the module still imports, so the tests run anywhere
    winreg = None

INSTALLER_TITLE = 'Tapir Add-On Installer'
LATEST_RELEASE_API_URL = 'https://api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest'
# The newest releases, betas (every green build of main, a pre-release) among them.
NEWEST_RELEASES_API_URL = 'https://api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases?per_page=10'
LATEST_RELEASE_DOWNLOAD_URL = 'https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/'
MANUAL_INSTALL_URL = 'https://github.com/ENZYME-APD/tapir-archicad-automation#installation'
TAPIR_SUBFOLDER_NAME = 'Tapir'
# The Add-Ons folder name of each Archicad language version, as listed by
# Graphisoft ("Addon folder name in different languages" in the Archicad C++
# API community forum). Most versions use Add-Ons; the localized ones are below.
# Older versions spelled ArchiCAD, newer ones Archicad: names are compared
# case-insensitively.
LOCALIZED_ADDONS_FOLDER_NAMES = [
    'Add-Ons',                      # AUS, AUT, CHE, CHI, DEN, GER, GRE, INT, ITA, JPN, NED, NOR, NZE, SWE, TAI, USA
    'Extensões',                    # BRA, POR
    'Doplnky ArchiCADu',            # CZE
    'ArchiCAD-laajennukset',        # FIN
    'Extensions',                   # FRA
    'Kiegészítök',                  # HUN
    'Kiegészítők',                  # HUN, alternative spelling
    '애드온',                        # KOR
    'Dodatki',                      # POL
    'Расширения ArchiCAD',          # RUS
    'Extensiones ArchiCAD',         # SPA
    'Add-On\'lar',                  # TUR
]
ADDONS_FOLDER_MARKER_FILE_NAME = 'XReadCfg.txt'
ADDONS_FOLDER_MARKER_MAX_DEPTH = 2
USER_AGENT = 'TapirInstaller'
DOWNLOAD_TIMEOUT_SECONDS = 60
# GitHub answers a release download with a 5xx now and then, or drops the
# connection, for a few minutes at a time. A download that fails like that is
# tried again after these waits (seconds); any other failure is reported at once.
DOWNLOAD_RETRY_WAITS_SECONDS = (5, 15, 30)
PERMISSION_DENIED_TEXT = 'Permission denied. Close Archicad if it is running, or choose Install for me.'
# The first bytes of the add-on assets: the Windows add-on is a DLL, the macOS
# one is zipped. A proxy or web filter may answer with a page of its own.
ASSET_FILE_SIGNATURES = { '.apx' : b'MZ', '.zip' : b'PK\x03\x04' }
ARCHICAD_DID_NOT_QUIT_TEXT = 'Archicad did not quit ({0}), so Tapir was not updated. Start the update again from Archicad.'
WAITING_FOR_ARCHICAD_TEXT = 'If Archicad asks whether to save your changes, answer it in Archicad.'
UPDATE_CANCELLED_TEXT = ('The update was cancelled. Archicad was not closed by the installer. '
    'If Archicad closes anyway, start it again and retry the update from Archicad.')
# Shown when another update of the same Archicad runs, the same texts as the
# legacy update script shows. Quitting Archicad before that update asks it to
# quit would make that update fail, so the user is told to quit only while
# that update waits for Archicad to quit.
UPDATE_RUNNING_TEXT = 'Tapir is being updated already. Wait for that update to finish: it closes Archicad itself and starts it again.'
UPDATE_WAITING_FOR_QUIT_TEXT = ('Tapir is being updated already, and that update waits for Archicad to quit. '
    'Quit Archicad to finish it; Archicad is then started again.')
# What the update that holds the lock does, written after the first byte of
# the lock file, which is the locked one (on Windows, no other file handle
# can read a locked byte, not even one of the same process), as the legacy
# update script does: 'quitting' while it waits for Archicad to quit,
# otherwise 'updating'. Both have 8 bytes, so each overwrites the other.
LOCK_STATE_OFFSET = 1
LOCK_STATE_WAITING_FOR_QUIT = b'quitting'
LOCK_STATE_UPDATING = b'updating'
# Update mode: how long Archicad gets to answer a command (and, once
# connected, when checked whether it still runs), how long it gets to quit in
# console mode (the GUI waits until the user cancels), when the GUI says what
# it waits for, and how long the add-on file may stay locked after that.
ARCHICAD_COMMAND_TIMEOUT_SECONDS = 10
ARCHICAD_ANSWER_TIMEOUT_SECONDS = 2
ARCHICAD_QUIT_TIMEOUT_SECONDS = 120
ARCHICAD_QUIT_NOTICE_SECONDS = 5
ARCHICAD_PROCESS_EXIT_TIMEOUT_SECONDS = 60
ARCHICAD_POLL_INTERVAL_SECONDS = 1.0
REPLACE_RETRY_TIMEOUT_SECONDS = 60
# The waiting mode replaces the add-on once its Archicad process has exited:
# a file still locked a few seconds later is held by another Archicad (or
# for a moment by an antivirus scanner), so it gives up soon.
WAITING_REPLACE_RETRY_TIMEOUT_SECONDS = 5
# How often the waiting mode looks again for a running Archicad of the
# add-on's version, once the processes it was told about have exited.
ARCHICAD_RUNNING_POLL_SECONDS = 5
# How long the lock of another update is waited for: the legacy update script
# holds it while it starts the installer, and releases it right after.
UPDATE_LOCK_WAIT_SECONDS = 3

# Every text the user sees, one table per language, with the codes of the
# Add-On's language versions (archicad-addon/Sources/LOCALIZATION.md says how
# to translate them). A text that a table lacks is shown in English (INT).
# {0}, {1}, ... are filled in by GetText. The texts that the legacy update
# script shows too are the constants above, so the INT ones stay the same as
# the script's (test_update_mode.py checks it).
DEFAULT_LANGUAGE = 'INT'
TEXTS = {
    'INT' : {
        # The window
        'installerTitle' : INSTALLER_TITLE,
        'checkingRelease' : 'Checking the latest Tapir release...',
        'latestRelease' : 'Latest Tapir release: {0}',
        'latestReleaseWithUpdates' : 'Latest Tapir release: {0} (update available for {1} Archicad version(s))',
        'sectionInstallations' : 'ARCHICAD INSTALLATIONS',
        'sectionUpdate' : 'TAPIR UPDATE',
        'detectingInstallations' : 'Detecting Archicad installations...',
        'preparingUpdate' : 'Preparing the update...',
        'noArchicadOnComputer' : 'No Archicad installation was found on this computer.',
        'unsupportedArchicad' : 'The latest Tapir release does not support Archicad {0}.',
        'showManualInstructions' : 'Show the manual installation instructions',
        'detectionFailed' : 'Failed to detect Archicad installations: {0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : 'Select all',
        'selectNone' : 'Select none',
        'selectedCount' : '{0} of {1} selected',
        'buttonInstall' : 'Install',
        'buttonUninstall' : 'Uninstall',
        'statusUninstallOnly' : 'Uninstall only',
        'buttonUpdate' : 'Update',
        'buttonClose' : 'Close',
        'buttonCancel' : 'Cancel',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : 'Not installed',
        'statusInstalled' : 'Installed',
        'statusInstalledVersion' : 'Installed {0}',
        'statusUpdateAvailable' : 'Update {0} → {1}',
        'statusReadyToUpdate' : 'Ready to update',
        'statusDownloading' : 'Downloading...',
        'statusDownloadingPercent' : 'Downloading {0}%',
        'statusWaitingToInstall' : 'Waiting to install',
        'statusInstalling' : 'Installing...',
        'statusClosingArchicad' : 'Closing Archicad...',
        'statusWaitingForArchicad' : 'Waiting for Archicad...',
        'statusRestartingArchicad' : 'Restarting Archicad...',
        'statusCancelling' : 'Cancelling...',
        'statusWaitingForOtherArchicad' : 'Waiting for another Archicad that uses this Tapir...',
        'waitingNeedsAdministrator' : 'Tapir was not updated: replacing it needs administrator rights, which were not given. Start the update again from Archicad.',
        'confirmCancelWaiting' : 'Cancel the update? Tapir is then not updated when Archicad closes.',
        'statusDownloaded' : 'Downloaded',
        'statusUpdated' : 'Updated',
        'statusCancelled' : 'Cancelled',
        'statusUninstalled' : 'Uninstalled',
        'statusFailed' : 'Failed',
        # The results
        'installedForAll' : 'Tapir was installed for {0} Archicad version(s). Restart Archicad to load the Add-On.',
        'installedForSome' : 'Tapir was installed for {0} of {1} Archicad version(s).\n{2}',
        'uninstallFinished' : 'Finished uninstalling the Tapir Add-On.',
        'uninstallFailed' : 'Failed to uninstall the Tapir Add-On.\n{0}',
        'versionError' : 'Archicad {0}: {1}',
        'noAddOnForThisVersion' : 'No add-on for this version',
        # The update
        'waitingForArchicadHint' : WAITING_FOR_ARCHICAD_TEXT,
        'updateCancelled' : UPDATE_CANCELLED_TEXT,
        'updateRunning' : UPDATE_RUNNING_TEXT,
        'updateWaitingForQuit' : UPDATE_WAITING_FOR_QUIT_TEXT,
        'archicadDidNotQuit' : ARCHICAD_DID_NOT_QUIT_TEXT,
        'quittingRefused' : 'quitting was refused',
        'quittingCancelled' : 'was quitting cancelled?',
        'updated' : 'Tapir was updated to {0}.',
        'latestVersion' : 'the latest version',
        'archicadIsStartingAgain' : 'Archicad is starting again.',
        'archicadWasStartedAgain' : 'Archicad was started again.',
        'startUpdateAgain' : 'Start the update again from Archicad.',
        'restartFailed' : 'Archicad could not be started again: {0}',
        'oldBundleNotDeleted' : 'Its old version could not be deleted: delete {0} by hand.',
        'archicadConnectionFailed' : 'Failed to connect to Archicad on port {0}: {1}',
        'archicadCommandFailed' : 'Archicad failed to execute {0}: {1}',
        'mappedDrive' : ('The Tapir Add-On to update is on drive {0}, which the installer, running as administrator, cannot see '
            '(a mapped network drive?): {1}. Install the update manually: {2}'),
        'addOnToUpdateNotFound' : 'The Tapir Add-On to update was not found: {0}',
        'notAnAddOnBundle' : 'Not an add-on bundle: {0}',
        'notAnAddOnFile' : 'Not an add-on file (.apx): {0}',
        # The update when Archicad closes (--waitForArchicadExit)
        'waitingForArchicadExitHint' : 'Tapir is updated when Archicad closes. You can keep working in Archicad.',
        'waitingCancelled' : 'The update was cancelled. Tapir is not updated; start the update again from Archicad.',
        'waitingReplaceFailed' : ('Tapir was not updated: {0} Archicad was not started again. '
            'The next Archicad start offers the update again.'),
        'archicadNotStartedAgain' : 'Archicad was not started again.',
        # Installing and replacing the add-on
        'permissionDenied' : PERMISSION_DENIED_TEXT,
        'releaseInfoFailed' : 'Failed to get the latest Tapir release from GitHub: {0}',
        'noAddOnForVersion' : 'No Tapir Add-On is available for Archicad {0} in release {1}.',
        'downloadFailed' : 'Failed to download {0}: {1}',
        'downloadIncomplete' : 'Failed to download {0}: received {1} bytes instead of {2}.',
        'downloadNotAddOn' : 'Failed to download {0}: the received file is not the add-on (was it blocked by a proxy?).',
        'adminInstallFailed' : 'Failed to install with administrator privileges: {0}',
        'installFailed' : 'Failed to install (close Archicad and retry): {0}',
        'addOnsFolderMissing' : 'The Add-Ons folder does not exist: {0}',
        'extractFailed' : 'Failed to extract {0}: {1}',
        'notOneBundle' : '{0} does not contain exactly one add-on bundle.',
        'copyNextToFailed' : 'Failed to copy the add-on next to {0}: {1}',
        'replaceFailed' : 'Failed to replace {0}: {1}',
        'replaceAndMoveBackFailed' : 'Failed to replace {0}: {1}. The old add-on could not be moved back either: rename {2} back by hand.',
        # Install for me, or for all users
        'sectionInstallFor' : 'INSTALL',
        'installForMe' : 'Install for me (no administrator rights needed)',
        'installForAllUsers' : 'Install for all users of this computer (needs administrator rights)',
        'closeArchicad' : 'Close Archicad {0} to finish installing Tapir.',
        'closeArchicadToUninstall' : 'Close Archicad {0} to finish uninstalling Tapir.',
        'startArchicadOnce' : 'Start Archicad {0} once and close it, then press Retry.',
        'startArchicadOnceConsole' : 'Start Archicad {0} once and close it, then run the installer again.',
        'installedForAllUsersAlready' : ('Tapir for Archicad {0} is installed for all users, and it is updated there. '
            'Ask your administrator to remove it to install your own copy.'),
        'allUsersCopyLeft' : ('Tapir for Archicad {0} is also installed for all users of this computer. '
            'Uninstall it for all users (needs administrator rights) to remove it.'),
        'forMeElevated' : ('The installer runs as administrator, so it cannot install for you: the Archicad settings it would change '
            'are the administrator\'s, which may not be yours. Start it without administrator rights, or choose Install for all users.'),
        'elevationFailed' : 'The installer could not be started with administrator rights (error {0}).',
        'startedAsAdministrator' : 'The installer was started again with administrator rights.',
        'buttonRetry' : 'Retry',
        'buttonSkipVersion' : 'Skip this version',
        'statusSkipped' : 'Skipped',
        'skippedVersion' : 'Archicad {0} was skipped.',
        'forMeAndAllUsers' : '--forMe and --allUsers cannot be combined.',
        # Console mode
        'foundInstallations' : 'Found Archicad installations:',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1}), Tapir {2} installed',
        'noArchicadFound' : 'No Archicad installation was found. See {0} for manual installation.',
        'archicadVersionNotFound' : 'No Archicad {0} installation was found.',
        'wouldInstall' : 'Would install {0} into {1}',
        'installed' : 'Installed {0} into {1}',
        'wouldInstallForMe' : 'Would install {0} for you into {1}',
        'installedForMe' : 'Installed {0} for you into {1}',
        'alreadyUpToDate' : 'Tapir {0} for Archicad {1} is up to date in {2}: nothing downloaded (--reinstall installs it again)',
        'uninstalledForMe' : 'Uninstalled your Tapir from {0}',
        'wouldUninstall' : 'Would uninstall Tapir from {0}',
        'uninstalled' : 'Uninstalled Tapir from {0}',
        'notInstalledIn' : 'Tapir was not installed in {0}',
        'consoleDone' : 'Done. Restart Archicad to load the Tapir Add-On.',
        'consoleUpdating' : 'Updating the Tapir Add-On of Archicad {0}: {1}',
        'dryRun' : 'Would {0}',
        'dryRunQuit' : 'quit Archicad on port {0}',
        'dryRunReplace' : 'replace {0} with {1}',
        'dryRunRestart' : 'restart Archicad',
        'dryRunWaiting' : 'Would wait for the Archicad process {0} to exit, then replace {1} with {2}',
        'dryRunStepSeparator' : ', ',
        'consoleError' : 'ERROR: {0}',
        'ignoringUnknownOptions' : 'Ignoring unknown options: {0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : 'Invalid --versions value: {0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder requires --versions with exactly one Archicad version.',
        'portAndPidNeedAddOnFile' : '--archicadPort and --archicadPid require --addOnFile.',
        'addOnFileCannotBeCombined' : '--addOnFile cannot be combined with --addOnsFolder, --uninstall or --mockRoot.',
        'addOnFileNeedsOneVersion' : '--addOnFile requires --versions with exactly one Archicad version.',
        'pidNeedsPort' : '--archicadPid requires --archicadPort.',
        'waitNeedsPid' : '--waitForArchicadExit requires --archicadPid.',
        'pendingMarkerNeedsWait' : '--pendingMarker requires --waitForArchicadExit.',
        'invalidPort' : 'Invalid --archicadPort value: {0}',
        'invalidPid' : 'Invalid --archicadPid value: {0}',
        'addOnFileNeedsPath' : '--addOnFile requires the path of the Tapir Add-On to update.',
    },
    # German: formal (Sie), the site's terms (Installer, Add-On, Release).
    'GER' : {
        # The window
        'installerTitle' : 'Tapir Add-On-Installer',
        'checkingRelease' : 'Das neueste Tapir-Release wird geprüft...',
        'latestRelease' : 'Neuestes Tapir-Release: {0}',
        'latestReleaseWithUpdates' : 'Neuestes Tapir-Release: {0} (Update für {1} Archicad-Version(en) verfügbar)',
        'sectionInstallations' : 'ARCHICAD-INSTALLATIONEN',
        'sectionUpdate' : 'TAPIR-UPDATE',
        'detectingInstallations' : 'Archicad-Installationen werden gesucht...',
        'preparingUpdate' : 'Das Update wird vorbereitet...',
        'noArchicadOnComputer' : 'Auf diesem Computer wurde keine Archicad-Installation gefunden.',
        'unsupportedArchicad' : 'Die neueste Tapir-Version unterstützt Archicad {0} nicht.',
        'showManualInstructions' : 'Anleitung zur manuellen Installation anzeigen',
        'detectionFailed' : 'Die Archicad-Installationen konnten nicht erkannt werden: {0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : 'Alle auswählen',
        'selectNone' : 'Keine auswählen',
        'selectedCount' : '{0} von {1} ausgewählt',
        'buttonInstall' : 'Installieren',
        'buttonUninstall' : 'Deinstallieren',
        'statusUninstallOnly' : 'Nur deinstallieren',
        'buttonUpdate' : 'Aktualisieren',
        'buttonClose' : 'Schließen',
        'buttonCancel' : 'Abbrechen',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : 'Nicht installiert',
        'statusInstalled' : 'Installiert',
        'statusInstalledVersion' : 'Installiert {0}',
        'statusUpdateAvailable' : 'Update {0} → {1}',
        'statusReadyToUpdate' : 'Bereit zum Update',
        'statusDownloading' : 'Herunterladen...',
        'statusDownloadingPercent' : 'Herunterladen {0} %',
        'statusWaitingToInstall' : 'In Warteschlange',
        'statusInstalling' : 'Installieren...',
        'statusClosingArchicad' : 'Archicad wird beendet...',
        'statusWaitingForArchicad' : 'Warten auf Archicad...',
        'statusRestartingArchicad' : 'Archicad startet neu...',
        'statusCancelling' : 'Abbrechen...',
        'waitingForArchicadExitHint' : 'Tapir wird aktualisiert, wenn Archicad geschlossen wird. Sie können in Archicad weiterarbeiten.',
        'waitingCancelled' : 'Die Aktualisierung wurde abgebrochen. Tapir wurde nicht aktualisiert; starten Sie die Aktualisierung erneut aus Archicad.',
        'waitingReplaceFailed' : 'Tapir wurde nicht aktualisiert: {0} Archicad wurde nicht erneut gestartet. Der nächste Start von Archicad bietet die Aktualisierung erneut an.',
        'archicadNotStartedAgain' : 'Archicad wurde nicht erneut gestartet.',
        'dryRunWaiting' : 'Würde warten, bis der Archicad-Prozess {0} beendet ist, und dann {1} durch {2} ersetzen',
        'waitNeedsPid' : '--waitForArchicadExit erfordert --archicadPid.',
        'pendingMarkerNeedsWait' : '--pendingMarker erfordert --waitForArchicadExit.',
        'statusWaitingForOtherArchicad' : 'Warten auf ein anderes Archicad, das dieses Tapir verwendet...',
        'waitingNeedsAdministrator' : 'Tapir wurde nicht aktualisiert: Das Ersetzen erfordert Administratorrechte, die nicht erteilt wurden. Starten Sie die Aktualisierung erneut aus Archicad.',
        'confirmCancelWaiting' : 'Aktualisierung abbrechen? Tapir wird dann beim Schließen von Archicad nicht aktualisiert.',
        'statusDownloaded' : 'Heruntergeladen',
        'statusUpdated' : 'Aktualisiert',
        'statusCancelled' : 'Abgebrochen',
        'statusUninstalled' : 'Deinstalliert',
        'statusFailed' : 'Fehlgeschlagen',
        # The results
        'installedForAll' : 'Tapir wurde für {0} Archicad-Version(en) installiert. Starten Sie Archicad neu, um das Add-On zu laden.',
        'installedForSome' : 'Tapir wurde für {0} von {1} Archicad-Version(en) installiert.\n{2}',
        'uninstallFinished' : 'Das Tapir Add-On wurde deinstalliert.',
        'uninstallFailed' : 'Das Tapir Add-On konnte nicht deinstalliert werden.\n{0}',
        'versionError' : 'Archicad {0}: {1}',
        'noAddOnForThisVersion' : 'Kein Add-On für diese Version',
        # The update
        'waitingForArchicadHint' : 'Wenn Archicad fragt, ob Ihre Änderungen gesichert werden sollen, antworten Sie in Archicad.',
        'updateCancelled' : ('Das Update wurde abgebrochen. Der Installer hat Archicad nicht geschlossen. '
            'Falls Archicad sich trotzdem schließt, starten Sie es wieder und wiederholen Sie das Update aus Archicad.'),
        'updateRunning' : 'Tapir wird bereits aktualisiert. Warten Sie, bis dieses Update fertig ist: Es schließt Archicad selbst und startet es wieder.',
        'updateWaitingForQuit' : ('Tapir wird bereits aktualisiert, und dieses Update wartet darauf, dass Archicad beendet wird. '
            'Beenden Sie Archicad, um es abzuschließen; Archicad wird danach wieder gestartet.'),
        'archicadDidNotQuit' : 'Archicad wurde nicht beendet ({0}), daher wurde Tapir nicht aktualisiert. Starten Sie das Update erneut aus Archicad.',
        'quittingRefused' : 'das Beenden wurde abgelehnt',
        'quittingCancelled' : 'wurde das Beenden abgebrochen?',
        'updated' : 'Tapir wurde auf {0} aktualisiert.',
        'latestVersion' : 'die neueste Version',
        'archicadIsStartingAgain' : 'Archicad wird wieder gestartet.',
        'archicadWasStartedAgain' : 'Archicad wurde wieder gestartet.',
        'startUpdateAgain' : 'Starten Sie das Update erneut aus Archicad.',
        'restartFailed' : 'Archicad konnte nicht wieder gestartet werden: {0}',
        'oldBundleNotDeleted' : 'Die alte Version konnte nicht gelöscht werden: Löschen Sie {0} von Hand.',
        'archicadConnectionFailed' : 'Die Verbindung zu Archicad auf Port {0} ist fehlgeschlagen: {1}',
        'archicadCommandFailed' : 'Archicad konnte {0} nicht ausführen: {1}',
        'mappedDrive' : ('Das zu aktualisierende Tapir Add-On liegt auf Laufwerk {0}, das der als Administrator laufende Installer nicht sehen kann '
            '(ein verbundenes Netzlaufwerk?): {1}. Installieren Sie das Update manuell: {2}'),
        'addOnToUpdateNotFound' : 'Das zu aktualisierende Tapir Add-On wurde nicht gefunden: {0}',
        'notAnAddOnBundle' : 'Kein Add-On-Bundle: {0}',
        'notAnAddOnFile' : 'Keine Add-On-Datei (.apx): {0}',
        # Installing and replacing the add-on
        'permissionDenied' : 'Zugriff verweigert. Schließen Sie Archicad, falls es läuft, oder wählen Sie „Für mich installieren“.',
        'releaseInfoFailed' : 'Das neueste Tapir-Release konnte nicht von GitHub abgerufen werden: {0}',
        'noAddOnForVersion' : 'Im Release {1} gibt es kein Tapir Add-On für Archicad {0}.',
        'downloadFailed' : '{0} konnte nicht heruntergeladen werden: {1}',
        'downloadIncomplete' : '{0} konnte nicht heruntergeladen werden: {1} statt {2} Bytes empfangen.',
        'downloadNotAddOn' : '{0} konnte nicht heruntergeladen werden: Die empfangene Datei ist nicht das Add-On (wurde sie von einem Proxy blockiert?).',
        'adminInstallFailed' : 'Die Installation mit Administratorrechten ist fehlgeschlagen: {0}',
        'installFailed' : 'Die Installation ist fehlgeschlagen (schließen Sie Archicad und versuchen Sie es erneut): {0}',
        'addOnsFolderMissing' : 'Der Ordner Add-Ons existiert nicht: {0}',
        'extractFailed' : '{0} konnte nicht entpackt werden: {1}',
        'notOneBundle' : '{0} enthält nicht genau ein Add-On-Bundle.',
        'copyNextToFailed' : 'Das Add-On konnte nicht neben {0} kopiert werden: {1}',
        'replaceFailed' : '{0} konnte nicht ersetzt werden: {1}',
        'replaceAndMoveBackFailed' : ('{0} konnte nicht ersetzt werden: {1}. Auch das alte Add-On konnte nicht zurückverschoben werden: '
            'Benennen Sie {2} von Hand zurück.'),
        # Install for me, or for all users
        'sectionInstallFor' : 'INSTALLIEREN',
        'installForMe' : 'Für mich installieren (keine Administratorrechte nötig)',
        'installForAllUsers' : 'Für alle Benutzer dieses Computers installieren (Administratorrechte nötig)',
        'closeArchicad' : 'Schließen Sie Archicad {0}, um die Installation von Tapir abzuschließen.',
        'closeArchicadToUninstall' : 'Schließen Sie Archicad {0}, um die Deinstallation von Tapir abzuschließen.',
        'startArchicadOnce' : 'Starten Sie Archicad {0} einmal und schließen Sie es, dann klicken Sie auf Wiederholen.',
        'startArchicadOnceConsole' : 'Starten Sie Archicad {0} einmal und schließen Sie es, dann führen Sie den Installer erneut aus.',
        'installedForAllUsersAlready' : ('Tapir für Archicad {0} ist für alle Benutzer installiert und wird dort aktualisiert. '
            'Bitten Sie Ihren Administrator, es zu entfernen, um Ihre eigene Kopie zu installieren.'),
        'allUsersCopyLeft' : ('Tapir für Archicad {0} ist auch für alle Benutzer dieses Computers installiert. '
            'Deinstallieren Sie es für alle Benutzer (Administratorrechte nötig), um es zu entfernen.'),
        'forMeElevated' : ('Der Installer läuft als Administrator und kann daher nicht für Sie installieren: Die Archicad-Einstellungen, '
            'die er ändern würde, sind die des Administrators, die nicht Ihre sein müssen. Starten Sie ihn ohne Administratorrechte, '
            'oder wählen Sie „Für alle Benutzer installieren“.'),
        'elevationFailed' : 'Der Installer konnte nicht mit Administratorrechten gestartet werden (Fehler {0}).',
        'startedAsAdministrator' : 'Der Installer wurde mit Administratorrechten neu gestartet.',
        'buttonRetry' : 'Wiederholen',
        'buttonSkipVersion' : 'Diese Version überspringen',
        'statusSkipped' : 'Übersprungen',
        'skippedVersion' : 'Archicad {0} wurde übersprungen.',
        'forMeAndAllUsers' : '--forMe und --allUsers können nicht kombiniert werden.',
        # Console mode
        'foundInstallations' : 'Gefundene Archicad-Installationen:',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1}), Tapir {2} installiert',
        'noArchicadFound' : 'Es wurde keine Archicad-Installation gefunden. Zur manuellen Installation siehe {0}.',
        'archicadVersionNotFound' : 'Es wurde keine Installation von Archicad {0} gefunden.',
        'wouldInstall' : 'Würde {0} in {1} installieren',
        'installed' : '{0} in {1} installiert',
        'wouldInstallForMe' : 'Würde {0} für Sie in {1} installieren',
        'installedForMe' : '{0} für Sie in {1} installiert',
        'alreadyUpToDate' : 'Tapir {0} für Archicad {1} ist in {2} aktuell: nichts heruntergeladen (--reinstall installiert es erneut)',
        'uninstalledForMe' : 'Ihr Tapir wurde aus {0} deinstalliert',
        'wouldUninstall' : 'Würde Tapir aus {0} deinstallieren',
        'uninstalled' : 'Tapir wurde aus {0} deinstalliert',
        'notInstalledIn' : 'Tapir war nicht in {0} installiert',
        'consoleDone' : 'Fertig. Starten Sie Archicad neu, um das Tapir Add-On zu laden.',
        'consoleUpdating' : 'Das Tapir Add-On von Archicad {0} wird aktualisiert: {1}',
        'dryRun' : 'Würde {0}',
        'dryRunQuit' : 'Archicad auf Port {0} beenden',
        'dryRunReplace' : '{0} durch {1} ersetzen',
        'dryRunRestart' : 'Archicad neu starten',
        'dryRunStepSeparator' : ', ',
        'consoleError' : 'FEHLER: {0}',
        'ignoringUnknownOptions' : 'Unbekannte Optionen werden ignoriert: {0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : 'Ungültiger Wert für --versions: {0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder erfordert --versions mit genau einer Archicad-Version.',
        'portAndPidNeedAddOnFile' : '--archicadPort und --archicadPid erfordern --addOnFile.',
        'addOnFileCannotBeCombined' : '--addOnFile kann nicht mit --addOnsFolder, --uninstall oder --mockRoot kombiniert werden.',
        'addOnFileNeedsOneVersion' : '--addOnFile erfordert --versions mit genau einer Archicad-Version.',
        'pidNeedsPort' : '--archicadPid erfordert --archicadPort.',
        'invalidPort' : 'Ungültiger Wert für --archicadPort: {0}',
        'invalidPid' : 'Ungültiger Wert für --archicadPid: {0}',
        'addOnFileNeedsPath' : '--addOnFile erfordert den Pfad des zu aktualisierenden Tapir Add-Ons.',
    },
    # French: formal (vous), the site's terms (installateur, add-on, version).
    'FRA' : {
        # The window
        'installerTitle' : 'Installateur de l\'add-on Tapir',
        'checkingRelease' : 'Recherche de la dernière version de Tapir...',
        'latestRelease' : 'Dernière version de Tapir : {0}',
        'latestReleaseWithUpdates' : 'Dernière version de Tapir : {0} (mise à jour disponible pour {1} version(s) d\'Archicad)',
        'sectionInstallations' : 'INSTALLATIONS D\'ARCHICAD',
        'sectionUpdate' : 'MISE À JOUR DE TAPIR',
        'detectingInstallations' : 'Recherche des installations d\'Archicad...',
        'preparingUpdate' : 'Préparation de la mise à jour...',
        'noArchicadOnComputer' : 'Aucune installation d\'Archicad n\'a été trouvée sur cet ordinateur.',
        'unsupportedArchicad' : 'La dernière version de Tapir ne prend pas en charge Archicad {0}.',
        'showManualInstructions' : 'Afficher les instructions d\'installation manuelle',
        'detectionFailed' : 'Impossible de détecter les installations d\'Archicad : {0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : 'Tout sélectionner',
        'selectNone' : 'Tout désélectionner',
        'selectedCount' : '{0} sur {1} sélectionnée(s)',
        'buttonInstall' : 'Installer',
        'buttonUninstall' : 'Désinstaller',
        'statusUninstallOnly' : 'Désinstallation uniquement',
        'buttonUpdate' : 'Mettre à jour',
        'buttonClose' : 'Fermer',
        'buttonCancel' : 'Annuler',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : 'Non installé',
        'statusInstalled' : 'Installé',
        'statusInstalledVersion' : 'Installé {0}',
        'statusUpdateAvailable' : 'Mise à jour {0} → {1}',
        'statusReadyToUpdate' : 'Prêt à mettre à jour',
        'statusDownloading' : 'Téléchargement...',
        'statusDownloadingPercent' : 'Téléchargement {0} %',
        'statusWaitingToInstall' : 'En attente',
        'statusInstalling' : 'Installation...',
        'statusClosingArchicad' : 'Fermeture d\'Archicad...',
        'statusWaitingForArchicad' : 'Attente d\'Archicad...',
        'statusRestartingArchicad' : 'Redémarrage d\'Archicad...',
        'statusCancelling' : 'Annulation...',
        'waitingForArchicadExitHint' : "Tapir sera mis à jour à la fermeture d'Archicad. Vous pouvez continuer à travailler dans Archicad.",
        'waitingCancelled' : "La mise à jour a été annulée. Tapir n'est pas mis à jour ; relancez la mise à jour depuis Archicad.",
        'waitingReplaceFailed' : "Tapir n'a pas été mis à jour : {0} Archicad n'a pas été redémarré. Le prochain démarrage d'Archicad proposera à nouveau la mise à jour.",
        'archicadNotStartedAgain' : "Archicad n'a pas été redémarré.",
        'dryRunWaiting' : 'Attendrait la fin du processus Archicad {0}, puis remplacerait {1} par {2}',
        'waitNeedsPid' : '--waitForArchicadExit exige --archicadPid.',
        'pendingMarkerNeedsWait' : '--pendingMarker exige --waitForArchicadExit.',
        'statusWaitingForOtherArchicad' : "En attente d'un autre Archicad qui utilise ce Tapir...",
        'waitingNeedsAdministrator' : "Tapir n'a pas été mis à jour : le remplacer exige des droits d'administrateur, qui n'ont pas été accordés. Relancez la mise à jour depuis Archicad.",
        'confirmCancelWaiting' : "Annuler la mise à jour ? Tapir ne sera alors pas mis à jour à la fermeture d'Archicad.",
        'statusDownloaded' : 'Téléchargé',
        'statusUpdated' : 'Mis à jour',
        'statusCancelled' : 'Annulé',
        'statusUninstalled' : 'Désinstallé',
        'statusFailed' : 'Échec',
        # The results
        'installedForAll' : 'Tapir a été installé pour {0} version(s) d\'Archicad. Redémarrez Archicad pour charger l\'add-on.',
        'installedForSome' : 'Tapir a été installé pour {0} version(s) d\'Archicad sur {1}.\n{2}',
        'uninstallFinished' : 'La désinstallation de l\'add-on Tapir est terminée.',
        'uninstallFailed' : 'Impossible de désinstaller l\'add-on Tapir.\n{0}',
        'versionError' : 'Archicad {0} : {1}',
        'noAddOnForThisVersion' : 'Pas d\'add-on pour cette version',
        # The update
        'waitingForArchicadHint' : 'Si Archicad demande s\'il faut enregistrer vos modifications, répondez dans Archicad.',
        'updateCancelled' : ('La mise à jour a été annulée. L\'installateur n\'a pas fermé Archicad. '
            'Si Archicad se ferme quand même, redémarrez-le et relancez la mise à jour depuis Archicad.'),
        'updateRunning' : 'Tapir est déjà en cours de mise à jour. Attendez la fin de cette mise à jour : elle ferme Archicad elle-même et le redémarre.',
        'updateWaitingForQuit' : ('Tapir est déjà en cours de mise à jour, et cette mise à jour attend qu\'Archicad soit quitté. '
            'Quittez Archicad pour la terminer ; Archicad est ensuite redémarré.'),
        'archicadDidNotQuit' : 'Archicad n\'a pas été quitté ({0}), Tapir n\'a donc pas été mis à jour. Relancez la mise à jour depuis Archicad.',
        'quittingRefused' : 'la fermeture a été refusée',
        'quittingCancelled' : 'la fermeture a-t-elle été annulée ?',
        'updated' : 'Tapir a été mis à jour vers {0}.',
        'latestVersion' : 'la dernière version',
        'archicadIsStartingAgain' : 'Archicad redémarre.',
        'archicadWasStartedAgain' : 'Archicad a été redémarré.',
        'startUpdateAgain' : 'Relancez la mise à jour depuis Archicad.',
        'restartFailed' : 'Archicad n\'a pas pu être redémarré : {0}',
        'oldBundleNotDeleted' : 'Son ancienne version n\'a pas pu être supprimée : supprimez {0} à la main.',
        'archicadConnectionFailed' : 'Impossible de se connecter à Archicad sur le port {0} : {1}',
        'archicadCommandFailed' : 'Archicad n\'a pas pu exécuter {0} : {1}',
        'mappedDrive' : ('L\'add-on Tapir à mettre à jour se trouve sur le lecteur {0}, que l\'installateur, exécuté en tant qu\'administrateur, '
            'ne voit pas (un lecteur réseau mappé ?) : {1}. Installez la mise à jour manuellement : {2}'),
        'addOnToUpdateNotFound' : 'L\'add-on Tapir à mettre à jour est introuvable : {0}',
        'notAnAddOnBundle' : 'Ce n\'est pas un bundle d\'add-on : {0}',
        'notAnAddOnFile' : 'Ce n\'est pas un fichier d\'add-on (.apx) : {0}',
        # Installing and replacing the add-on
        'permissionDenied' : 'Accès refusé. Fermez Archicad s\'il est ouvert, ou choisissez « Installer pour moi ».',
        'releaseInfoFailed' : 'Impossible d\'obtenir la dernière version de Tapir depuis GitHub : {0}',
        'noAddOnForVersion' : 'Aucun add-on Tapir n\'est disponible pour Archicad {0} dans la version {1}.',
        'downloadFailed' : 'Impossible de télécharger {0} : {1}',
        'downloadIncomplete' : 'Impossible de télécharger {0} : {1} octets reçus au lieu de {2}.',
        'downloadNotAddOn' : 'Impossible de télécharger {0} : le fichier reçu n\'est pas l\'add-on (a-t-il été bloqué par un proxy ?).',
        'adminInstallFailed' : 'Échec de l\'installation avec les droits d\'administrateur : {0}',
        'installFailed' : 'Échec de l\'installation (fermez Archicad et réessayez) : {0}',
        'addOnsFolderMissing' : 'Le dossier des add-ons n\'existe pas : {0}',
        'extractFailed' : 'Impossible d\'extraire {0} : {1}',
        'notOneBundle' : '{0} ne contient pas exactement un bundle d\'add-on.',
        'copyNextToFailed' : 'Impossible de copier l\'add-on à côté de {0} : {1}',
        'replaceFailed' : 'Impossible de remplacer {0} : {1}',
        'replaceAndMoveBackFailed' : ('Impossible de remplacer {0} : {1}. L\'ancien add-on n\'a pas pu être remis en place non plus : '
            'renommez {2} à la main.'),
        # Install for me, or for all users
        'sectionInstallFor' : 'INSTALLER',
        'installForMe' : 'Installer pour moi (sans droits d\'administrateur)',
        'installForAllUsers' : 'Installer pour tous les utilisateurs de cet ordinateur (droits d\'administrateur requis)',
        'closeArchicad' : 'Fermez Archicad {0} pour terminer l\'installation de Tapir.',
        'closeArchicadToUninstall' : 'Fermez Archicad {0} pour terminer la désinstallation de Tapir.',
        'startArchicadOnce' : 'Démarrez Archicad {0} une fois et fermez-le, puis cliquez sur Réessayer.',
        'startArchicadOnceConsole' : 'Démarrez Archicad {0} une fois et fermez-le, puis relancez l\'installateur.',
        'installedForAllUsersAlready' : ('Tapir pour Archicad {0} est installé pour tous les utilisateurs, et il y est mis à jour. '
            'Demandez à votre administrateur de le retirer pour installer votre propre copie.'),
        'allUsersCopyLeft' : ('Tapir pour Archicad {0} est aussi installé pour tous les utilisateurs de cet ordinateur. '
            'Désinstallez-le pour tous les utilisateurs (droits d\'administrateur requis) pour le retirer.'),
        'forMeElevated' : ('L\'installateur s\'exécute en tant qu\'administrateur, il ne peut donc pas installer pour vous : les réglages '
            'd\'Archicad qu\'il modifierait sont ceux de l\'administrateur, qui ne sont peut-être pas les vôtres. Lancez-le sans droits '
            'd\'administrateur, ou choisissez « Installer pour tous les utilisateurs ».'),
        'elevationFailed' : 'L\'installateur n\'a pas pu être lancé avec les droits d\'administrateur (erreur {0}).',
        'startedAsAdministrator' : 'L\'installateur a été relancé avec les droits d\'administrateur.',
        'buttonRetry' : 'Réessayer',
        'buttonSkipVersion' : 'Ignorer cette version',
        'statusSkipped' : 'Ignoré',
        'skippedVersion' : 'Archicad {0} a été ignoré.',
        'forMeAndAllUsers' : '--forMe et --allUsers ne peuvent pas être combinés.',
        # Console mode
        'foundInstallations' : 'Installations d\'Archicad trouvées :',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1}), Tapir {2} installé',
        'noArchicadFound' : 'Aucune installation d\'Archicad n\'a été trouvée. Voir {0} pour l\'installation manuelle.',
        'archicadVersionNotFound' : 'Aucune installation d\'Archicad {0} n\'a été trouvée.',
        'wouldInstall' : 'Installerait {0} dans {1}',
        'installed' : '{0} installé dans {1}',
        'wouldInstallForMe' : 'Installerait {0} pour vous dans {1}',
        'installedForMe' : '{0} installé pour vous dans {1}',
        'alreadyUpToDate' : 'Tapir {0} pour Archicad {1} est à jour dans {2} : rien n\'a été téléchargé (--reinstall le réinstalle)',
        'uninstalledForMe' : 'Votre Tapir a été désinstallé de {0}',
        'wouldUninstall' : 'Désinstallerait Tapir de {0}',
        'uninstalled' : 'Tapir désinstallé de {0}',
        'notInstalledIn' : 'Tapir n\'était pas installé dans {0}',
        'consoleDone' : 'Terminé. Redémarrez Archicad pour charger l\'add-on Tapir.',
        'consoleUpdating' : 'Mise à jour de l\'add-on Tapir d\'Archicad {0} : {1}',
        'dryRun' : 'Simulation : {0}',
        'dryRunQuit' : 'quitter Archicad sur le port {0}',
        'dryRunReplace' : 'remplacer {0} par {1}',
        'dryRunRestart' : 'redémarrer Archicad',
        'dryRunStepSeparator' : ', ',
        'consoleError' : 'ERREUR : {0}',
        'ignoringUnknownOptions' : 'Options inconnues ignorées : {0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : 'Valeur de --versions non valide : {0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder exige --versions avec exactement une version d\'Archicad.',
        'portAndPidNeedAddOnFile' : '--archicadPort et --archicadPid exigent --addOnFile.',
        'addOnFileCannotBeCombined' : '--addOnFile ne peut pas être combiné avec --addOnsFolder, --uninstall ou --mockRoot.',
        'addOnFileNeedsOneVersion' : '--addOnFile exige --versions avec exactement une version d\'Archicad.',
        'pidNeedsPort' : '--archicadPid exige --archicadPort.',
        'invalidPort' : 'Valeur de --archicadPort non valide : {0}',
        'invalidPid' : 'Valeur de --archicadPid non valide : {0}',
        'addOnFileNeedsPath' : '--addOnFile exige le chemin de l\'add-on Tapir à mettre à jour.',
    },
    # Spanish: informal (tú) as on the site, its terms (instalador, add-on, versión).
    'SPA' : {
        # The window
        'installerTitle' : 'Instalador del add-on Tapir',
        'checkingRelease' : 'Buscando la última versión de Tapir...',
        'latestRelease' : 'Última versión de Tapir: {0}',
        'latestReleaseWithUpdates' : 'Última versión de Tapir: {0} (actualización disponible para {1} versión(es) de Archicad)',
        'sectionInstallations' : 'INSTALACIONES DE ARCHICAD',
        'sectionUpdate' : 'ACTUALIZACIÓN DE TAPIR',
        'detectingInstallations' : 'Buscando instalaciones de Archicad...',
        'preparingUpdate' : 'Preparando la actualización...',
        'noArchicadOnComputer' : 'No se encontró ninguna instalación de Archicad en este ordenador.',
        'unsupportedArchicad' : 'La última versión de Tapir no es compatible con Archicad {0}.',
        'showManualInstructions' : 'Mostrar las instrucciones de instalación manual',
        'detectionFailed' : 'No se pudieron detectar las instalaciones de Archicad: {0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : 'Seleccionar todo',
        'selectNone' : 'Deseleccionar todo',
        'selectedCount' : '{0} de {1} seleccionadas',
        'buttonInstall' : 'Instalar',
        'buttonUninstall' : 'Desinstalar',
        'statusUninstallOnly' : 'Solo desinstalar',
        'buttonUpdate' : 'Actualizar',
        'buttonClose' : 'Cerrar',
        'buttonCancel' : 'Cancelar',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : 'No instalado',
        'statusInstalled' : 'Instalado',
        'statusInstalledVersion' : 'Instalado {0}',
        'statusUpdateAvailable' : 'Actualizar {0} → {1}',
        'statusReadyToUpdate' : 'Listo para actualizar',
        'statusDownloading' : 'Descargando...',
        'statusDownloadingPercent' : 'Descargando {0} %',
        'statusWaitingToInstall' : 'En espera',
        'statusInstalling' : 'Instalando...',
        'statusClosingArchicad' : 'Cerrando Archicad...',
        'statusWaitingForArchicad' : 'Esperando a Archicad...',
        'statusRestartingArchicad' : 'Reiniciando Archicad...',
        'statusCancelling' : 'Cancelando...',
        'waitingForArchicadExitHint' : 'Tapir se actualizará cuando cierres Archicad. Puedes seguir trabajando en Archicad.',
        'waitingCancelled' : 'Se canceló la actualización. Tapir no se actualizó; vuelve a iniciar la actualización desde Archicad.',
        'waitingReplaceFailed' : 'Tapir no se actualizó: {0} Archicad no se volvió a iniciar. El próximo inicio de Archicad volverá a ofrecer la actualización.',
        'archicadNotStartedAgain' : 'Archicad no se volvió a iniciar.',
        'dryRunWaiting' : 'Esperaría a que termine el proceso de Archicad {0} y luego reemplazaría {1} por {2}',
        'waitNeedsPid' : '--waitForArchicadExit requiere --archicadPid.',
        'pendingMarkerNeedsWait' : '--pendingMarker requiere --waitForArchicadExit.',
        'statusWaitingForOtherArchicad' : 'Esperando a otro Archicad que usa este Tapir...',
        'waitingNeedsAdministrator' : 'Tapir no se actualizó: reemplazarlo requiere derechos de administrador, que no se concedieron. Vuelve a iniciar la actualización desde Archicad.',
        'confirmCancelWaiting' : '¿Cancelar la actualización? Tapir no se actualizará entonces al cerrar Archicad.',
        'statusDownloaded' : 'Descargado',
        'statusUpdated' : 'Actualizado',
        'statusCancelled' : 'Cancelado',
        'statusUninstalled' : 'Desinstalado',
        'statusFailed' : 'Error',
        # The results
        'installedForAll' : 'Tapir se instaló para {0} versión(es) de Archicad. Reinicia Archicad para cargar el add-on.',
        'installedForSome' : 'Tapir se instaló para {0} de {1} versión(es) de Archicad.\n{2}',
        'uninstallFinished' : 'Se terminó de desinstalar el add-on Tapir.',
        'uninstallFailed' : 'No se pudo desinstalar el add-on Tapir.\n{0}',
        'versionError' : 'Archicad {0}: {1}',
        'noAddOnForThisVersion' : 'No hay add-on para esta versión',
        # The update
        'waitingForArchicadHint' : 'Si Archicad pregunta si quieres guardar los cambios, responde en Archicad.',
        'updateCancelled' : ('Se canceló la actualización. El instalador no cerró Archicad. '
            'Si Archicad se cierra de todos modos, vuelve a iniciarlo y repite la actualización desde Archicad.'),
        'updateRunning' : 'Tapir ya se está actualizando. Espera a que termine esa actualización: ella misma cierra Archicad y lo vuelve a iniciar.',
        'updateWaitingForQuit' : ('Tapir ya se está actualizando, y esa actualización espera a que se cierre Archicad. '
            'Cierra Archicad para terminarla; después Archicad se vuelve a iniciar.'),
        'archicadDidNotQuit' : 'Archicad no se cerró ({0}), así que Tapir no se actualizó. Vuelve a iniciar la actualización desde Archicad.',
        'quittingRefused' : 'se rechazó el cierre',
        'quittingCancelled' : '¿se canceló el cierre?',
        'updated' : 'Tapir se actualizó a {0}.',
        'latestVersion' : 'la última versión',
        'archicadIsStartingAgain' : 'Archicad se está iniciando de nuevo.',
        'archicadWasStartedAgain' : 'Archicad se inició de nuevo.',
        'startUpdateAgain' : 'Vuelve a iniciar la actualización desde Archicad.',
        'restartFailed' : 'No se pudo volver a iniciar Archicad: {0}',
        'oldBundleNotDeleted' : 'No se pudo eliminar su versión anterior: elimina {0} a mano.',
        'archicadConnectionFailed' : 'No se pudo conectar con Archicad en el puerto {0}: {1}',
        'archicadCommandFailed' : 'Archicad no pudo ejecutar {0}: {1}',
        'mappedDrive' : ('El add-on Tapir que hay que actualizar está en la unidad {0}, que el instalador, al ejecutarse como administrador, '
            'no puede ver (¿una unidad de red asignada?): {1}. Instala la actualización manualmente: {2}'),
        'addOnToUpdateNotFound' : 'No se encontró el add-on Tapir que hay que actualizar: {0}',
        'notAnAddOnBundle' : 'No es un bundle de add-on: {0}',
        'notAnAddOnFile' : 'No es un archivo de add-on (.apx): {0}',
        # Installing and replacing the add-on
        'permissionDenied' : 'Permiso denegado. Cierra Archicad si está abierto, o elige «Instalar para mí».',
        'releaseInfoFailed' : 'No se pudo obtener la última versión de Tapir de GitHub: {0}',
        'noAddOnForVersion' : 'No hay ningún add-on Tapir para Archicad {0} en la versión {1}.',
        'downloadFailed' : 'No se pudo descargar {0}: {1}',
        'downloadIncomplete' : 'No se pudo descargar {0}: se recibieron {1} bytes en lugar de {2}.',
        'downloadNotAddOn' : 'No se pudo descargar {0}: el archivo recibido no es el add-on (¿lo bloqueó un proxy?).',
        'adminInstallFailed' : 'No se pudo instalar con derechos de administrador: {0}',
        'installFailed' : 'No se pudo instalar (cierra Archicad y vuelve a intentarlo): {0}',
        'addOnsFolderMissing' : 'La carpeta de add-ons no existe: {0}',
        'extractFailed' : 'No se pudo extraer {0}: {1}',
        'notOneBundle' : '{0} no contiene exactamente un bundle de add-on.',
        'copyNextToFailed' : 'No se pudo copiar el add-on junto a {0}: {1}',
        'replaceFailed' : 'No se pudo reemplazar {0}: {1}',
        'replaceAndMoveBackFailed' : ('No se pudo reemplazar {0}: {1}. Tampoco se pudo devolver el add-on anterior a su sitio: '
            'vuelve a cambiar el nombre de {2} a mano.'),
        # Install for me, or for all users
        'sectionInstallFor' : 'INSTALAR',
        'installForMe' : 'Instalar para mí (no requiere derechos de administrador)',
        'installForAllUsers' : 'Instalar para todos los usuarios de este ordenador (requiere derechos de administrador)',
        'closeArchicad' : 'Cierra Archicad {0} para terminar de instalar Tapir.',
        'closeArchicadToUninstall' : 'Cierra Archicad {0} para terminar de desinstalar Tapir.',
        'startArchicadOnce' : 'Inicia Archicad {0} una vez y ciérralo; luego pulsa Reintentar.',
        'startArchicadOnceConsole' : 'Inicia Archicad {0} una vez y ciérralo; luego vuelve a ejecutar el instalador.',
        'installedForAllUsersAlready' : ('Tapir para Archicad {0} está instalado para todos los usuarios, y se actualiza allí. '
            'Pide a tu administrador que lo quite para instalar tu propia copia.'),
        'allUsersCopyLeft' : ('Tapir para Archicad {0} también está instalado para todos los usuarios de este ordenador. '
            'Desinstálalo para todos los usuarios (requiere derechos de administrador) para quitarlo.'),
        'forMeElevated' : ('El instalador se ejecuta como administrador, así que no puede instalar para ti: los ajustes de Archicad que '
            'cambiaría son los del administrador, que pueden no ser los tuyos. Inícialo sin derechos de administrador, '
            'o elige «Instalar para todos los usuarios».'),
        'elevationFailed' : 'No se pudo iniciar el instalador con derechos de administrador (error {0}).',
        'startedAsAdministrator' : 'El instalador se volvió a iniciar con derechos de administrador.',
        'buttonRetry' : 'Reintentar',
        'buttonSkipVersion' : 'Omitir esta versión',
        'statusSkipped' : 'Omitido',
        'skippedVersion' : 'Se omitió Archicad {0}.',
        'forMeAndAllUsers' : '--forMe y --allUsers no se pueden combinar.',
        # Console mode
        'foundInstallations' : 'Instalaciones de Archicad encontradas:',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1}), Tapir {2} instalado',
        'noArchicadFound' : 'No se encontró ninguna instalación de Archicad. Consulta {0} para instalarlo manualmente.',
        'archicadVersionNotFound' : 'No se encontró ninguna instalación de Archicad {0}.',
        'wouldInstall' : 'Se instalaría {0} en {1}',
        'installed' : 'Se instaló {0} en {1}',
        'wouldInstallForMe' : 'Se instalaría {0} para ti en {1}',
        'installedForMe' : 'Se instaló {0} para ti en {1}',
        'alreadyUpToDate' : 'Tapir {0} para Archicad {1} está actualizado en {2}: no se descargó nada (--reinstall lo vuelve a instalar)',
        'uninstalledForMe' : 'Se desinstaló tu Tapir de {0}',
        'wouldUninstall' : 'Se desinstalaría Tapir de {0}',
        'uninstalled' : 'Se desinstaló Tapir de {0}',
        'notInstalledIn' : 'Tapir no estaba instalado en {0}',
        'consoleDone' : 'Listo. Reinicia Archicad para cargar el add-on Tapir.',
        'consoleUpdating' : 'Actualizando el add-on Tapir de Archicad {0}: {1}',
        'dryRun' : 'Simulación: {0}',
        'dryRunQuit' : 'cerrar Archicad en el puerto {0}',
        'dryRunReplace' : 'reemplazar {0} por {1}',
        'dryRunRestart' : 'reiniciar Archicad',
        'dryRunStepSeparator' : ', ',
        'consoleError' : 'ERROR: {0}',
        'ignoringUnknownOptions' : 'Se ignoran las opciones desconocidas: {0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : 'Valor de --versions no válido: {0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder requiere --versions con exactamente una versión de Archicad.',
        'portAndPidNeedAddOnFile' : '--archicadPort y --archicadPid requieren --addOnFile.',
        'addOnFileCannotBeCombined' : '--addOnFile no se puede combinar con --addOnsFolder, --uninstall ni --mockRoot.',
        'addOnFileNeedsOneVersion' : '--addOnFile requiere --versions con exactamente una versión de Archicad.',
        'pidNeedsPort' : '--archicadPid requiere --archicadPort.',
        'invalidPort' : 'Valor de --archicadPort no válido: {0}',
        'invalidPid' : 'Valor de --archicadPid no válido: {0}',
        'addOnFileNeedsPath' : '--addOnFile requiere la ruta del add-on Tapir que hay que actualizar.',
    },
    # Italian: informal (tu) as on the site, its terms (installer, add-on, release).
    'ITA' : {
        # The window
        'installerTitle' : 'Installer dell\'add-on Tapir',
        'checkingRelease' : 'Verifica dell\'ultima release di Tapir...',
        'latestRelease' : 'Ultima release di Tapir: {0}',
        'latestReleaseWithUpdates' : 'Ultima release di Tapir: {0} (aggiornamento disponibile per {1} versione/i di Archicad)',
        'sectionInstallations' : 'INSTALLAZIONI DI ARCHICAD',
        'sectionUpdate' : 'AGGIORNAMENTO DI TAPIR',
        'detectingInstallations' : 'Ricerca delle installazioni di Archicad...',
        'preparingUpdate' : 'Preparazione dell\'aggiornamento...',
        'noArchicadOnComputer' : 'Non è stata trovata alcuna installazione di Archicad su questo computer.',
        'unsupportedArchicad' : 'La versione più recente di Tapir non supporta Archicad {0}.',
        'showManualInstructions' : 'Mostra le istruzioni per l\'installazione manuale',
        'detectionFailed' : 'Impossibile rilevare le installazioni di Archicad: {0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : 'Seleziona tutto',
        'selectNone' : 'Deseleziona tutto',
        'selectedCount' : '{0} di {1} selezionate',
        'buttonInstall' : 'Installa',
        'buttonUninstall' : 'Disinstalla',
        'statusUninstallOnly' : 'Solo disinstallazione',
        'buttonUpdate' : 'Aggiorna',
        'buttonClose' : 'Chiudi',
        'buttonCancel' : 'Annulla',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : 'Non installato',
        'statusInstalled' : 'Installato',
        'statusInstalledVersion' : 'Installato {0}',
        'statusUpdateAvailable' : 'Aggiorna {0} → {1}',
        'statusReadyToUpdate' : 'Pronto per aggiornare',
        'statusDownloading' : 'Download...',
        'statusDownloadingPercent' : 'Download {0}%',
        'statusWaitingToInstall' : 'In attesa',
        'statusInstalling' : 'Installazione...',
        'statusClosingArchicad' : 'Chiusura di Archicad...',
        'statusWaitingForArchicad' : 'In attesa di Archicad...',
        'statusRestartingArchicad' : 'Riavvio di Archicad...',
        'statusCancelling' : 'Annullamento...',
        'waitingForArchicadExitHint' : 'Tapir verrà aggiornato alla chiusura di Archicad. Puoi continuare a lavorare in Archicad.',
        'waitingCancelled' : "L'aggiornamento è stato annullato. Tapir non è stato aggiornato; avvia di nuovo l'aggiornamento da Archicad.",
        'waitingReplaceFailed' : "Tapir non è stato aggiornato: {0} Archicad non è stato riavviato. Il prossimo avvio di Archicad offrirà di nuovo l'aggiornamento.",
        'archicadNotStartedAgain' : 'Archicad non è stato riavviato.',
        'dryRunWaiting' : 'Attenderebbe la fine del processo di Archicad {0}, poi sostituirebbe {1} con {2}',
        'waitNeedsPid' : '--waitForArchicadExit richiede --archicadPid.',
        'pendingMarkerNeedsWait' : '--pendingMarker richiede --waitForArchicadExit.',
        'statusWaitingForOtherArchicad' : 'In attesa di un altro Archicad che usa questo Tapir...',
        'waitingNeedsAdministrator' : "Tapir non è stato aggiornato: sostituirlo richiede diritti di amministratore, che non sono stati concessi. Avvia di nuovo l'aggiornamento da Archicad.",
        'confirmCancelWaiting' : "Annullare l'aggiornamento? Tapir non verrà quindi aggiornato alla chiusura di Archicad.",
        'statusDownloaded' : 'Scaricato',
        'statusUpdated' : 'Aggiornato',
        'statusCancelled' : 'Annullato',
        'statusUninstalled' : 'Disinstallato',
        'statusFailed' : 'Non riuscito',
        # The results
        'installedForAll' : 'Tapir è stato installato per {0} versione/i di Archicad. Riavvia Archicad per caricare l\'add-on.',
        'installedForSome' : 'Tapir è stato installato per {0} di {1} versione/i di Archicad.\n{2}',
        'uninstallFinished' : 'Disinstallazione dell\'add-on Tapir completata.',
        'uninstallFailed' : 'Impossibile disinstallare l\'add-on Tapir.\n{0}',
        'versionError' : 'Archicad {0}: {1}',
        'noAddOnForThisVersion' : 'Nessun add-on per questa versione',
        # The update
        'waitingForArchicadHint' : 'Se Archicad chiede se salvare le modifiche, rispondi in Archicad.',
        'updateCancelled' : ('L\'aggiornamento è stato annullato. L\'installer non ha chiuso Archicad. '
            'Se Archicad si chiude comunque, riavvialo e riprova l\'aggiornamento da Archicad.'),
        'updateRunning' : 'Tapir è già in fase di aggiornamento. Attendi che quell\'aggiornamento finisca: chiude Archicad da solo e lo riavvia.',
        'updateWaitingForQuit' : ('Tapir è già in fase di aggiornamento, e quell\'aggiornamento attende la chiusura di Archicad. '
            'Chiudi Archicad per completarlo; Archicad viene poi riavviato.'),
        'archicadDidNotQuit' : 'Archicad non si è chiuso ({0}), quindi Tapir non è stato aggiornato. Avvia di nuovo l\'aggiornamento da Archicad.',
        'quittingRefused' : 'la chiusura è stata rifiutata',
        'quittingCancelled' : 'la chiusura è stata annullata?',
        'updated' : 'Tapir è stato aggiornato a {0}.',
        'latestVersion' : 'l\'ultima versione',
        'archicadIsStartingAgain' : 'Archicad si sta riavviando.',
        'archicadWasStartedAgain' : 'Archicad è stato riavviato.',
        'startUpdateAgain' : 'Avvia di nuovo l\'aggiornamento da Archicad.',
        'restartFailed' : 'Impossibile riavviare Archicad: {0}',
        'oldBundleNotDeleted' : 'Non è stato possibile eliminare la sua vecchia versione: elimina {0} a mano.',
        'archicadConnectionFailed' : 'Impossibile connettersi ad Archicad sulla porta {0}: {1}',
        'archicadCommandFailed' : 'Archicad non è riuscito a eseguire {0}: {1}',
        'mappedDrive' : ('L\'add-on Tapir da aggiornare si trova sull\'unità {0}, che l\'installer, in esecuzione come amministratore, '
            'non vede (un\'unità di rete mappata?): {1}. Installa l\'aggiornamento manualmente: {2}'),
        'addOnToUpdateNotFound' : 'L\'add-on Tapir da aggiornare non è stato trovato: {0}',
        'notAnAddOnBundle' : 'Non è un bundle di add-on: {0}',
        'notAnAddOnFile' : 'Non è un file di add-on (.apx): {0}',
        # Installing and replacing the add-on
        'permissionDenied' : 'Permesso negato. Chiudi Archicad se è in esecuzione, oppure scegli «Installa per me».',
        'releaseInfoFailed' : 'Impossibile ottenere l\'ultima release di Tapir da GitHub: {0}',
        'noAddOnForVersion' : 'Nessun add-on Tapir disponibile per Archicad {0} nella release {1}.',
        'downloadFailed' : 'Impossibile scaricare {0}: {1}',
        'downloadIncomplete' : 'Impossibile scaricare {0}: ricevuti {1} byte invece di {2}.',
        'downloadNotAddOn' : 'Impossibile scaricare {0}: il file ricevuto non è l\'add-on (è stato bloccato da un proxy?).',
        'adminInstallFailed' : 'Installazione con diritti di amministratore non riuscita: {0}',
        'installFailed' : 'Installazione non riuscita (chiudi Archicad e riprova): {0}',
        'addOnsFolderMissing' : 'La cartella Add-Ons non esiste: {0}',
        'extractFailed' : 'Impossibile estrarre {0}: {1}',
        'notOneBundle' : '{0} non contiene esattamente un bundle di add-on.',
        'copyNextToFailed' : 'Impossibile copiare l\'add-on accanto a {0}: {1}',
        'replaceFailed' : 'Impossibile sostituire {0}: {1}',
        'replaceAndMoveBackFailed' : ('Impossibile sostituire {0}: {1}. Non è stato possibile nemmeno rimettere a posto il vecchio add-on: '
            'rinomina {2} a mano.'),
        # Install for me, or for all users
        'sectionInstallFor' : 'INSTALLA',
        'installForMe' : 'Installa per me (non servono diritti di amministratore)',
        'installForAllUsers' : 'Installa per tutti gli utenti di questo computer (servono diritti di amministratore)',
        'closeArchicad' : 'Chiudi Archicad {0} per completare l\'installazione di Tapir.',
        'closeArchicadToUninstall' : 'Chiudi Archicad {0} per completare la disinstallazione di Tapir.',
        'startArchicadOnce' : 'Avvia Archicad {0} una volta e chiudilo, poi fai clic su Riprova.',
        'startArchicadOnceConsole' : 'Avvia Archicad {0} una volta e chiudilo, poi esegui di nuovo l\'installer.',
        'installedForAllUsersAlready' : ('Tapir per Archicad {0} è installato per tutti gli utenti, e viene aggiornato lì. '
            'Chiedi al tuo amministratore di rimuoverlo per installare la tua copia.'),
        'allUsersCopyLeft' : ('Tapir per Archicad {0} è installato anche per tutti gli utenti di questo computer. '
            'Disinstallalo per tutti gli utenti (servono diritti di amministratore) per rimuoverlo.'),
        'forMeElevated' : ('L\'installer è in esecuzione come amministratore, quindi non può installare per te: le impostazioni di Archicad '
            'che cambierebbe sono quelle dell\'amministratore, che potrebbero non essere le tue. Avvialo senza diritti di amministratore, '
            'oppure scegli «Installa per tutti gli utenti».'),
        'elevationFailed' : 'Impossibile avviare l\'installer con i diritti di amministratore (errore {0}).',
        'startedAsAdministrator' : 'L\'installer è stato riavviato con i diritti di amministratore.',
        'buttonRetry' : 'Riprova',
        'buttonSkipVersion' : 'Salta questa versione',
        'statusSkipped' : 'Saltato',
        'skippedVersion' : 'Archicad {0} è stato saltato.',
        'forMeAndAllUsers' : '--forMe e --allUsers non possono essere combinati.',
        # Console mode
        'foundInstallations' : 'Installazioni di Archicad trovate:',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1}), Tapir {2} installato',
        'noArchicadFound' : 'Non è stata trovata alcuna installazione di Archicad. Vedi {0} per l\'installazione manuale.',
        'archicadVersionNotFound' : 'Non è stata trovata alcuna installazione di Archicad {0}.',
        'wouldInstall' : 'Installerebbe {0} in {1}',
        'installed' : '{0} installato in {1}',
        'wouldInstallForMe' : 'Installerebbe {0} per te in {1}',
        'installedForMe' : '{0} installato per te in {1}',
        'alreadyUpToDate' : 'Tapir {0} per Archicad {1} è aggiornato in {2}: nulla scaricato (--reinstall lo installa di nuovo)',
        'uninstalledForMe' : 'Il tuo Tapir è stato disinstallato da {0}',
        'wouldUninstall' : 'Disinstallerebbe Tapir da {0}',
        'uninstalled' : 'Tapir disinstallato da {0}',
        'notInstalledIn' : 'Tapir non era installato in {0}',
        'consoleDone' : 'Fatto. Riavvia Archicad per caricare l\'add-on Tapir.',
        'consoleUpdating' : 'Aggiornamento dell\'add-on Tapir di Archicad {0}: {1}',
        'dryRun' : 'Simulazione: {0}',
        'dryRunQuit' : 'chiudere Archicad sulla porta {0}',
        'dryRunReplace' : 'sostituire {0} con {1}',
        'dryRunRestart' : 'riavviare Archicad',
        'dryRunStepSeparator' : ', ',
        'consoleError' : 'ERRORE: {0}',
        'ignoringUnknownOptions' : 'Opzioni sconosciute ignorate: {0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : 'Valore di --versions non valido: {0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder richiede --versions con esattamente una versione di Archicad.',
        'portAndPidNeedAddOnFile' : '--archicadPort e --archicadPid richiedono --addOnFile.',
        'addOnFileCannotBeCombined' : '--addOnFile non può essere combinato con --addOnsFolder, --uninstall o --mockRoot.',
        'addOnFileNeedsOneVersion' : '--addOnFile richiede --versions con esattamente una versione di Archicad.',
        'pidNeedsPort' : '--archicadPid richiede --archicadPort.',
        'invalidPort' : 'Valore di --archicadPort non valido: {0}',
        'invalidPid' : 'Valore di --archicadPid non valido: {0}',
        'addOnFileNeedsPath' : '--addOnFile richiede il percorso dell\'add-on Tapir da aggiornare.',
    },
    # Simplified Chinese, the site's terms (安装程序, 插件, 版本).
    'CHI' : {
        # The window
        'installerTitle' : 'Tapir 插件安装程序',
        'checkingRelease' : '正在检查 Tapir 的最新版本...',
        'latestRelease' : 'Tapir 最新版本：{0}',
        'latestReleaseWithUpdates' : 'Tapir 最新版本：{0}（{1} 个 Archicad 版本有可用更新）',
        'sectionInstallations' : 'Archicad 安装',
        'sectionUpdate' : 'Tapir 更新',
        'detectingInstallations' : '正在检测 Archicad 安装...',
        'preparingUpdate' : '正在准备更新...',
        'noArchicadOnComputer' : '在这台电脑上没有找到 Archicad 安装。',
        'unsupportedArchicad' : '最新版本的 Tapir 不支持 Archicad {0}。',
        'showManualInstructions' : '显示手动安装说明',
        'detectionFailed' : '无法检测 Archicad 安装：{0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : '全选',
        'selectNone' : '全不选',
        'selectedCount' : '已选择 {0} 个，共 {1} 个',
        'buttonInstall' : '安装',
        'buttonUninstall' : '卸载',
        'statusUninstallOnly' : '仅可卸载',
        'buttonUpdate' : '更新',
        'buttonClose' : '关闭',
        'buttonCancel' : '取消',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : '未安装',
        'statusInstalled' : '已安装',
        'statusInstalledVersion' : '已安装 {0}',
        'statusUpdateAvailable' : '更新 {0} → {1}',
        'statusReadyToUpdate' : '准备更新',
        'statusDownloading' : '正在下载...',
        'statusDownloadingPercent' : '正在下载 {0}%',
        'statusWaitingToInstall' : '等待安装',
        'statusInstalling' : '正在安装...',
        'statusClosingArchicad' : '正在关闭 Archicad...',
        'statusWaitingForArchicad' : '正在等待 Archicad...',
        'statusRestartingArchicad' : '正在重启 Archicad...',
        'statusCancelling' : '正在取消...',
        'waitingForArchicadExitHint' : 'Tapir 将在 Archicad 关闭时更新。你可以继续在 Archicad 中工作。',
        'waitingCancelled' : '更新已取消。Tapir 未更新；请从 Archicad 重新开始更新。',
        'waitingReplaceFailed' : 'Tapir 未更新：{0} Archicad 未重新启动。下次启动 Archicad 时会再次提供更新。',
        'archicadNotStartedAgain' : 'Archicad 未重新启动。',
        'dryRunWaiting' : '将等待 Archicad 进程 {0} 退出，然后用 {2} 替换 {1}',
        'waitNeedsPid' : '--waitForArchicadExit 需要 --archicadPid。',
        'pendingMarkerNeedsWait' : '--pendingMarker 需要 --waitForArchicadExit。',
        'statusWaitingForOtherArchicad' : '正在等待另一个使用此 Tapir 的 Archicad...',
        'waitingNeedsAdministrator' : 'Tapir 未更新：替换它需要管理员权限，但未获得授权。请从 Archicad 重新开始更新。',
        'confirmCancelWaiting' : '取消更新？这样 Archicad 关闭时 Tapir 将不会更新。',
        'statusDownloaded' : '已下载',
        'statusUpdated' : '已更新',
        'statusCancelled' : '已取消',
        'statusUninstalled' : '已卸载',
        'statusFailed' : '失败',
        # The results
        'installedForAll' : '已为 {0} 个 Archicad 版本安装 Tapir。请重启 Archicad 以加载插件。',
        'installedForSome' : '已为 {1} 个 Archicad 版本中的 {0} 个安装 Tapir。\n{2}',
        'uninstallFinished' : 'Tapir 插件已卸载完毕。',
        'uninstallFailed' : '无法卸载 Tapir 插件。\n{0}',
        'versionError' : 'Archicad {0}：{1}',
        'noAddOnForThisVersion' : '此版本没有插件',
        # The update
        'waitingForArchicadHint' : '如果 Archicad 询问是否保存更改，请在 Archicad 中回答。',
        'updateCancelled' : '更新已取消。安装程序没有关闭 Archicad。如果 Archicad 仍然关闭了，请重新启动它，并从 Archicad 中重试更新。',
        'updateRunning' : 'Tapir 已在更新中。请等待该更新完成：它会自行关闭 Archicad 并重新启动。',
        'updateWaitingForQuit' : 'Tapir 已在更新中，该更新正在等待 Archicad 退出。请退出 Archicad 以完成更新；之后 Archicad 会重新启动。',
        'archicadDidNotQuit' : 'Archicad 没有退出（{0}），因此 Tapir 没有更新。请从 Archicad 中重新开始更新。',
        'quittingRefused' : '退出被拒绝',
        'quittingCancelled' : '退出是否被取消了？',
        'updated' : 'Tapir 已更新到 {0}。',
        'latestVersion' : '最新版本',
        'archicadIsStartingAgain' : 'Archicad 正在重新启动。',
        'archicadWasStartedAgain' : 'Archicad 已重新启动。',
        'startUpdateAgain' : '请从 Archicad 中重新开始更新。',
        'restartFailed' : '无法重新启动 Archicad：{0}',
        'oldBundleNotDeleted' : '无法删除其旧版本：请手动删除 {0}。',
        'archicadConnectionFailed' : '无法连接端口 {0} 上的 Archicad：{1}',
        'archicadCommandFailed' : 'Archicad 无法执行 {0}：{1}',
        'mappedDrive' : '要更新的 Tapir 插件位于驱动器 {0}，以管理员身份运行的安装程序无法访问它（是映射的网络驱动器吗？）：{1}。请手动安装更新：{2}',
        'addOnToUpdateNotFound' : '找不到要更新的 Tapir 插件：{0}',
        'notAnAddOnBundle' : '不是插件 bundle：{0}',
        'notAnAddOnFile' : '不是插件文件 (.apx)：{0}',
        # Installing and replacing the add-on
        'permissionDenied' : '权限被拒绝。如果 Archicad 正在运行，请关闭它，或选择“为我安装”。',
        'releaseInfoFailed' : '无法从 GitHub 获取 Tapir 的最新版本：{0}',
        'noAddOnForVersion' : '版本 {1} 中没有适用于 Archicad {0} 的 Tapir 插件。',
        'downloadFailed' : '无法下载 {0}：{1}',
        'downloadIncomplete' : '无法下载 {0}：收到 {1} 字节，而不是 {2} 字节。',
        'downloadNotAddOn' : '无法下载 {0}：收到的文件不是插件（是否被代理拦截了？）。',
        'adminInstallFailed' : '无法以管理员权限安装：{0}',
        'installFailed' : '安装失败（请关闭 Archicad 后重试）：{0}',
        'addOnsFolderMissing' : 'Add-Ons 文件夹不存在：{0}',
        'extractFailed' : '无法解压 {0}：{1}',
        'notOneBundle' : '{0} 中包含的插件 bundle 不是正好一个。',
        'copyNextToFailed' : '无法将插件复制到 {0} 旁边：{1}',
        'replaceFailed' : '无法替换 {0}：{1}',
        'replaceAndMoveBackFailed' : '无法替换 {0}：{1}。旧插件也无法移回：请手动将 {2} 改回原名。',
        # Install for me, or for all users
        'sectionInstallFor' : '安装',
        'installForMe' : '为我安装（无需管理员权限）',
        'installForAllUsers' : '为这台电脑的所有用户安装（需要管理员权限）',
        'closeArchicad' : '请关闭 Archicad {0} 以完成 Tapir 的安装。',
        'closeArchicadToUninstall' : '请关闭 Archicad {0} 以完成 Tapir 的卸载。',
        'startArchicadOnce' : '请启动一次 Archicad {0} 并关闭它，然后点击“重试”。',
        'startArchicadOnceConsole' : '请启动一次 Archicad {0} 并关闭它，然后再次运行安装程序。',
        'installedForAllUsersAlready' : '适用于 Archicad {0} 的 Tapir 已为所有用户安装，并在那里更新。如需安装你自己的副本，请让管理员将其删除。',
        'allUsersCopyLeft' : '适用于 Archicad {0} 的 Tapir 也已为这台电脑的所有用户安装。要删除它，请为所有用户卸载它（需要管理员权限）。',
        'forMeElevated' : ('安装程序正以管理员身份运行，因此无法为你安装：它要更改的 Archicad 设置属于管理员，可能不是你的。'
            '请不使用管理员权限启动它，或选择“为所有用户安装”。'),
        'elevationFailed' : '无法以管理员权限启动安装程序（错误 {0}）。',
        'startedAsAdministrator' : '安装程序已以管理员权限重新启动。',
        'buttonRetry' : '重试',
        'buttonSkipVersion' : '跳过此版本',
        'statusSkipped' : '已跳过',
        'skippedVersion' : '已跳过 Archicad {0}。',
        'forMeAndAllUsers' : '--forMe 和 --allUsers 不能同时使用。',
        # Console mode
        'foundInstallations' : '找到的 Archicad 安装：',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1})，已安装 Tapir {2}',
        'noArchicadFound' : '没有找到 Archicad 安装。手动安装请参阅 {0}。',
        'archicadVersionNotFound' : '没有找到 Archicad {0} 的安装。',
        'wouldInstall' : '将把 {0} 安装到 {1}',
        'installed' : '已将 {0} 安装到 {1}',
        'wouldInstallForMe' : '将为你把 {0} 安装到 {1}',
        'installedForMe' : '已为你把 {0} 安装到 {1}',
        'alreadyUpToDate' : '{2} 中适用于 Archicad {1} 的 Tapir {0} 已是最新：未下载任何内容（--reinstall 会重新安装）',
        'uninstalledForMe' : '已从 {0} 卸载你的 Tapir',
        'wouldUninstall' : '将从 {0} 卸载 Tapir',
        'uninstalled' : '已从 {0} 卸载 Tapir',
        'notInstalledIn' : 'Tapir 未安装在 {0} 中',
        'consoleDone' : '完成。请重启 Archicad 以加载 Tapir 插件。',
        'consoleUpdating' : '正在更新 Archicad {0} 的 Tapir 插件：{1}',
        'dryRun' : '模拟运行：将{0}',
        'dryRunQuit' : '退出端口 {0} 上的 Archicad',
        'dryRunReplace' : '用 {1} 替换 {0}',
        'dryRunRestart' : '重启 Archicad',
        'dryRunStepSeparator' : '，',
        'consoleError' : '错误：{0}',
        'ignoringUnknownOptions' : '忽略未知选项：{0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : '无效的 --versions 值：{0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder 需要 --versions 正好指定一个 Archicad 版本。',
        'portAndPidNeedAddOnFile' : '--archicadPort 和 --archicadPid 需要 --addOnFile。',
        'addOnFileCannotBeCombined' : '--addOnFile 不能与 --addOnsFolder、--uninstall 或 --mockRoot 同时使用。',
        'addOnFileNeedsOneVersion' : '--addOnFile 需要 --versions 正好指定一个 Archicad 版本。',
        'pidNeedsPort' : '--archicadPid 需要 --archicadPort。',
        'invalidPort' : '无效的 --archicadPort 值：{0}',
        'invalidPid' : '无效的 --archicadPid 值：{0}',
        'addOnFileNeedsPath' : '--addOnFile 需要要更新的 Tapir 插件的路径。',
    },
    # Japanese: polite (です/ます), the site's terms (インストーラー, アドオン, リリース).
    'JPN' : {
        # The window
        'installerTitle' : 'Tapir アドオン インストーラー',
        'checkingRelease' : 'Tapir の最新リリースを確認しています...',
        'latestRelease' : 'Tapir の最新リリース：{0}',
        'latestReleaseWithUpdates' : 'Tapir の最新リリース：{0}（{1} 個の Archicad バージョンにアップデートがあります）',
        'sectionInstallations' : 'Archicad のインストール',
        'sectionUpdate' : 'Tapir のアップデート',
        'detectingInstallations' : 'Archicad のインストールを検出しています...',
        'preparingUpdate' : 'アップデートを準備しています...',
        'noArchicadOnComputer' : 'このコンピューターに Archicad のインストールが見つかりませんでした。',
        'unsupportedArchicad' : '最新の Tapir は Archicad {0} に対応していません。',
        'showManualInstructions' : '手動インストールの手順を表示',
        'detectionFailed' : 'Archicad のインストールを検出できませんでした：{0}',
        'archicadVersion' : 'Archicad {0}',
        'selectAll' : 'すべて選択',
        'selectNone' : '選択を解除',
        'selectedCount' : '{1} 個中 {0} 個を選択',
        'buttonInstall' : 'インストール',
        'buttonUninstall' : 'アンインストール',
        'statusUninstallOnly' : 'アンインストールのみ',
        'buttonUpdate' : 'アップデート',
        'buttonClose' : '閉じる',
        'buttonCancel' : 'キャンセル',
        # The status of an Archicad version (short: the badge has a fixed width)
        'statusNotInstalled' : '未インストール',
        'statusInstalled' : 'インストール済み',
        'statusInstalledVersion' : 'インストール済み {0}',
        'statusUpdateAvailable' : 'アップデート {0} → {1}',
        'statusReadyToUpdate' : 'アップデート準備完了',
        'statusDownloading' : 'ダウンロード中...',
        'statusDownloadingPercent' : 'ダウンロード中 {0}%',
        'statusWaitingToInstall' : 'インストール待ち',
        'statusInstalling' : 'インストール中...',
        'statusClosingArchicad' : 'Archicad を終了中...',
        'statusWaitingForArchicad' : 'Archicad を待機中...',
        'statusRestartingArchicad' : 'Archicad を再起動中...',
        'statusCancelling' : 'キャンセル中...',
        'waitingForArchicadExitHint' : 'Tapir は Archicad を閉じたときに更新されます。Archicad での作業を続けられます。',
        'waitingCancelled' : '更新はキャンセルされました。Tapir は更新されていません。Archicad から更新をもう一度開始してください。',
        'waitingReplaceFailed' : 'Tapir は更新されませんでした: {0} Archicad は再起動されませんでした。次回 Archicad を起動すると、更新が再度案内されます。',
        'archicadNotStartedAgain' : 'Archicad は再起動されませんでした。',
        'dryRunWaiting' : 'Archicad のプロセス {0} の終了を待ち、{1} を {2} で置き換えます',
        'waitNeedsPid' : '--waitForArchicadExit には --archicadPid が必要です。',
        'pendingMarkerNeedsWait' : '--pendingMarker には --waitForArchicadExit が必要です。',
        'statusWaitingForOtherArchicad' : 'この Tapir を使用している別の Archicad を待っています...',
        'waitingNeedsAdministrator' : 'Tapir は更新されませんでした: 置き換えには管理者権限が必要ですが、許可されませんでした。Archicad から更新をもう一度開始してください。',
        'confirmCancelWaiting' : '更新をキャンセルしますか? その場合、Archicad を閉じても Tapir は更新されません。',
        'statusDownloaded' : 'ダウンロード済み',
        'statusUpdated' : 'アップデート済み',
        'statusCancelled' : 'キャンセル済み',
        'statusUninstalled' : 'アンインストール済み',
        'statusFailed' : '失敗',
        # The results
        'installedForAll' : '{0} 個の Archicad バージョンに Tapir をインストールしました。アドオンを読み込むには Archicad を再起動してください。',
        'installedForSome' : '{1} 個中 {0} 個の Archicad バージョンに Tapir をインストールしました。\n{2}',
        'uninstallFinished' : 'Tapir アドオンのアンインストールが完了しました。',
        'uninstallFailed' : 'Tapir アドオンをアンインストールできませんでした。\n{0}',
        'versionError' : 'Archicad {0}：{1}',
        'noAddOnForThisVersion' : 'このバージョン用のアドオンはありません',
        # The update
        'waitingForArchicadHint' : 'Archicad が変更を保存するかどうか尋ねてきたら、Archicad で答えてください。',
        'updateCancelled' : ('アップデートはキャンセルされました。インストーラーは Archicad を閉じていません。'
            'それでも Archicad が閉じた場合は、もう一度起動して Archicad からアップデートをやり直してください。'),
        'updateRunning' : ('Tapir はすでにアップデート中です。そのアップデートが終わるまでお待ちください。'
            'そのアップデートが Archicad を自分で閉じ、再び起動します。'),
        'updateWaitingForQuit' : ('Tapir はすでにアップデート中で、そのアップデートは Archicad の終了を待っています。'
            '完了させるには Archicad を終了してください。その後 Archicad は再び起動されます。'),
        'archicadDidNotQuit' : 'Archicad が終了しなかったため（{0}）、Tapir はアップデートされませんでした。Archicad からアップデートをもう一度開始してください。',
        'quittingRefused' : '終了が拒否されました',
        'quittingCancelled' : '終了がキャンセルされましたか？',
        'updated' : 'Tapir を {0} にアップデートしました。',
        'latestVersion' : '最新バージョン',
        'archicadIsStartingAgain' : 'Archicad を再び起動しています。',
        'archicadWasStartedAgain' : 'Archicad を再び起動しました。',
        'startUpdateAgain' : 'Archicad からアップデートをもう一度開始してください。',
        'restartFailed' : 'Archicad を再び起動できませんでした：{0}',
        'oldBundleNotDeleted' : '古いバージョンを削除できませんでした。{0} を手動で削除してください。',
        'archicadConnectionFailed' : 'ポート {0} の Archicad に接続できませんでした：{1}',
        'archicadCommandFailed' : 'Archicad は {0} を実行できませんでした：{1}',
        'mappedDrive' : ('アップデートする Tapir アドオンはドライブ {0} にありますが、管理者として実行中のインストーラーからはこのドライブが見えません'
            '（割り当てられたネットワーク ドライブですか？）：{1}。アップデートを手動でインストールしてください：{2}'),
        'addOnToUpdateNotFound' : 'アップデートする Tapir アドオンが見つかりません：{0}',
        'notAnAddOnBundle' : 'アドオンのバンドルではありません：{0}',
        'notAnAddOnFile' : 'アドオンのファイル (.apx) ではありません：{0}',
        # Installing and replacing the add-on
        'permissionDenied' : 'アクセスが拒否されました。Archicad が実行中なら閉じるか、「自分用にインストール」を選んでください。',
        'releaseInfoFailed' : 'GitHub から Tapir の最新リリースを取得できませんでした：{0}',
        'noAddOnForVersion' : 'リリース {1} には Archicad {0} 用の Tapir アドオンがありません。',
        'downloadFailed' : '{0} をダウンロードできませんでした：{1}',
        'downloadIncomplete' : '{0} をダウンロードできませんでした：{2} バイトではなく {1} バイトを受信しました。',
        'downloadNotAddOn' : '{0} をダウンロードできませんでした：受信したファイルはアドオンではありません（プロキシにブロックされましたか？）。',
        'adminInstallFailed' : '管理者権限でインストールできませんでした：{0}',
        'installFailed' : 'インストールできませんでした（Archicad を閉じてやり直してください）：{0}',
        'addOnsFolderMissing' : 'Add-Ons フォルダーがありません：{0}',
        'extractFailed' : '{0} を展開できませんでした：{1}',
        'notOneBundle' : '{0} にはアドオンのバンドルがちょうど 1 つ含まれていません。',
        'copyNextToFailed' : 'アドオンを {0} の横にコピーできませんでした：{1}',
        'replaceFailed' : '{0} を置き換えられませんでした：{1}',
        'replaceAndMoveBackFailed' : '{0} を置き換えられませんでした：{1}。古いアドオンも元に戻せませんでした。{2} の名前を手動で元に戻してください。',
        # Install for me, or for all users
        'sectionInstallFor' : 'インストール',
        'installForMe' : '自分用にインストール（管理者権限は不要）',
        'installForAllUsers' : 'このコンピューターのすべてのユーザー用にインストール（管理者権限が必要）',
        'closeArchicad' : 'Tapir のインストールを完了するには Archicad {0} を閉じてください。',
        'closeArchicadToUninstall' : 'Tapir のアンインストールを完了するには Archicad {0} を閉じてください。',
        'startArchicadOnce' : 'Archicad {0} を一度起動して閉じてから、「再試行」を押してください。',
        'startArchicadOnceConsole' : 'Archicad {0} を一度起動して閉じてから、インストーラーをもう一度実行してください。',
        'installedForAllUsersAlready' : ('Archicad {0} 用の Tapir はすべてのユーザー用にインストールされており、そちらでアップデートされます。'
            '自分用のコピーをインストールするには、管理者に削除を依頼してください。'),
        'allUsersCopyLeft' : ('Archicad {0} 用の Tapir は、このコンピューターのすべてのユーザー用にもインストールされています。'
            '削除するには、すべてのユーザー用にアンインストールしてください（管理者権限が必要）。'),
        'forMeElevated' : ('インストーラーは管理者として実行されているため、あなた用にはインストールできません。変更される Archicad の設定は'
            '管理者のもので、あなたのものとは限りません。管理者権限なしで起動するか、「すべてのユーザー用にインストール」を選んでください。'),
        'elevationFailed' : 'インストーラーを管理者権限で起動できませんでした（エラー {0}）。',
        'startedAsAdministrator' : 'インストーラーを管理者権限で起動し直しました。',
        'buttonRetry' : '再試行',
        'buttonSkipVersion' : 'このバージョンをスキップ',
        'statusSkipped' : 'スキップ済み',
        'skippedVersion' : 'Archicad {0} をスキップしました。',
        'forMeAndAllUsers' : '--forMe と --allUsers は同時に指定できません。',
        # Console mode
        'foundInstallations' : '見つかった Archicad のインストール：',
        'consoleInstallation' : 'Archicad {0} ({1})',
        'consoleInstallationWithTapir' : 'Archicad {0} ({1})、Tapir {2} をインストール済み',
        'noArchicadFound' : 'Archicad のインストールが見つかりませんでした。手動インストールについては {0} を参照してください。',
        'archicadVersionNotFound' : 'Archicad {0} のインストールが見つかりませんでした。',
        'wouldInstall' : '{0} を {1} にインストールする予定',
        'installed' : '{0} を {1} にインストールしました',
        'wouldInstallForMe' : '{0} をあなた用に {1} にインストールする予定',
        'installedForMe' : '{0} をあなた用に {1} にインストールしました',
        'alreadyUpToDate' : '{2} の Archicad {1} 用 Tapir {0} は最新です。何もダウンロードしていません（--reinstall で再インストールします）',
        'uninstalledForMe' : '{0} からあなたの Tapir をアンインストールしました',
        'wouldUninstall' : '{0} から Tapir をアンインストールする予定',
        'uninstalled' : '{0} から Tapir をアンインストールしました',
        'notInstalledIn' : 'Tapir は {0} にインストールされていませんでした',
        'consoleDone' : '完了しました。Tapir アドオンを読み込むには Archicad を再起動してください。',
        'consoleUpdating' : 'Archicad {0} の Tapir アドオンをアップデートしています：{1}',
        'dryRun' : 'ドライラン：{0}',
        'dryRunQuit' : 'ポート {0} の Archicad を終了',
        'dryRunReplace' : '{0} を {1} で置き換え',
        'dryRunRestart' : 'Archicad を再起動',
        'dryRunStepSeparator' : '、',
        'consoleError' : 'エラー：{0}',
        'ignoringUnknownOptions' : '不明なオプションを無視します：{0}',
        # Wrong options (the option names are not translated)
        'invalidVersions' : '--versions の値が無効です：{0}',
        'addOnsFolderNeedsOneVersion' : '--addOnsFolder には、Archicad バージョンをちょうど 1 つ指定した --versions が必要です。',
        'portAndPidNeedAddOnFile' : '--archicadPort と --archicadPid には --addOnFile が必要です。',
        'addOnFileCannotBeCombined' : '--addOnFile は --addOnsFolder、--uninstall、--mockRoot と同時に指定できません。',
        'addOnFileNeedsOneVersion' : '--addOnFile には、Archicad バージョンをちょうど 1 つ指定した --versions が必要です。',
        'pidNeedsPort' : '--archicadPid には --archicadPort が必要です。',
        'invalidPort' : '--archicadPort の値が無効です：{0}',
        'invalidPid' : '--archicadPid の値が無効です：{0}',
        'addOnFileNeedsPath' : '--addOnFile には、アップデートする Tapir アドオンのパスが必要です。',
    },
}
# The codes of the Archicad language versions (the list of the Add-Ons
# folder names above), which --language accepts as they are.
ARCHICAD_LANGUAGE_CODES = [
    'AUS', 'AUT', 'BRA', 'CHE', 'CHI', 'CZE', 'DEN', 'FIN', 'FRA', 'GER', 'GRE', 'HUN', 'INT', 'ITA',
    'JPN', 'KOR', 'NED', 'NOR', 'NZE', 'POL', 'POR', 'RUS', 'SPA', 'SWE', 'TAI', 'TUR', 'USA',
]
# The code of the operating system's language (ISO 639), when Archicad has a
# language version in it. Brazilian Portuguese (BRA) and traditional Chinese
# (TAI) are told by the rest of the language tag; any other language is INT.
LANGUAGE_CODES_BY_ISO_LANGUAGE = {
    'cs' : 'CZE', 'da' : 'DEN', 'de' : 'GER', 'el' : 'GRE', 'es' : 'SPA', 'fi' : 'FIN', 'fr' : 'FRA',
    'hu' : 'HUN', 'it' : 'ITA', 'ja' : 'JPN', 'ko' : 'KOR', 'nb' : 'NOR', 'nl' : 'NED', 'nn' : 'NOR',
    'no' : 'NOR', 'pl' : 'POL', 'pt' : 'POR', 'ru' : 'RUS', 'sv' : 'SWE', 'tr' : 'TUR', 'zh' : 'CHI',
}
# The language of the texts, set once at the start by Main.
LANGUAGE = DEFAULT_LANGUAGE


# The Archicad language versions without a table of their own that use
# another language's texts: the Austrian and Swiss versions are German.
TEXT_LANGUAGES = {
    'AUT' : 'GER',
    'CHE' : 'GER',
}


def GetText (key, *arguments):
    # The text of the key in the current language, filled in with the
    # arguments. A text missing from the language, or one whose placeholders
    # do not fit the arguments, is shown in English.
    englishText = TEXTS[DEFAULT_LANGUAGE][key]
    text = TEXTS.get (TEXT_LANGUAGES.get (LANGUAGE, LANGUAGE), {}).get (key, englishText)
    if len (arguments) == 0:
        return text
    try:
        return text.format (*arguments)
    except (IndexError, KeyError, ValueError):
        return englishText.format (*arguments)


def SetLanguage (language):
    global LANGUAGE
    LANGUAGE = language


def GetLanguageCodeFromTag (languageTag):
    # The code of a language tag of the operating system or --language
    # (de-DE, de_DE.UTF-8, zh-Hant-TW, pt_BR, ...): INT for a language without
    # an Archicad language version, None for no language (empty, C, POSIX).
    if not isinstance (languageTag, str):
        return None
    parts = re.split (r'[-_.@]', languageTag.strip ().lower ())
    language = parts[0]
    if re.fullmatch (r'[a-z]{2,3}', language) is None:
        return None
    if language == 'pt' and 'br' in parts[1:]:
        return 'BRA'
    if language == 'zh' and any (part in ['hant', 'tw', 'hk', 'mo'] for part in parts[1:]):
        return 'TAI'
    return LANGUAGE_CODES_BY_ISO_LANGUAGE.get (language, DEFAULT_LANGUAGE)


def GetSystemLanguageTags ():
    # The language tags of the user's language, the most specific source
    # first. Each one may be None.
    languageTags = []
    if IsUsingWindows ():
        try:
            import ctypes
            import locale
            languageTags.append (locale.windows_locale.get (ctypes.windll.kernel32.GetUserDefaultUILanguage ()))
        except Exception:
            pass
    elif IsUsingMacOS ():
        # An application started from the Finder gets no LANG, so the
        # language comes from the user's preferred languages, the first one.
        try:
            result = subprocess.run (['defaults', 'read', '-g', 'AppleLanguages'], capture_output = True, text = True, timeout = 5)
            match = re.search (r'[A-Za-z]{2,3}(?:-[A-Za-z0-9]+)*', result.stdout)
            if match is not None:
                languageTags.append (match.group (0))
        except Exception:
            pass
    # The order in which gettext reads them; LANGUAGE is a list.
    for name in ['LANGUAGE', 'LC_ALL', 'LC_MESSAGES', 'LANG']:
        value = os.environ.get (name)
        if value:
            languageTags.append (value.split (':')[0])
    try:
        import locale
        languageTags.append (locale.getlocale ()[0])
    except Exception:
        pass
    return languageTags


def GetRequestedLanguage (requestedLanguage = None):
    # The code of --language, else of the system's language, else INT. An
    # Archicad language code is taken as it is, even without a table of its
    # own (its texts are English then).
    languageTags = [requestedLanguage] if requestedLanguage is not None else GetSystemLanguageTags ()
    for languageTag in languageTags:
        if isinstance (languageTag, str) and languageTag.strip ().upper () in ARCHICAD_LANGUAGE_CODES:
            return languageTag.strip ().upper ()
        languageCode = GetLanguageCodeFromTag (languageTag)
        if languageCode is not None:
            return languageCode
    return DEFAULT_LANGUAGE


def IsUsingWindows ():
    return platform.system () == 'Windows'


def IsUsingMacOS ():
    return platform.system () == 'Darwin'


class InstallerError (Exception):
    pass


class UpdateCancelledError (InstallerError):
    pass


class UpdateRunningError (InstallerError):
    pass


class IncompleteDownloadError (InstallerError):
    pass


class InstallerWarning (Exception):
    # Tapir was updated, but something is left to do by hand. Not an
    # InstallerError, so that it is not reported as a failure.
    pass


class ArchicadInstallation:
    def __init__ (self, version, installPath, addOnsFolderPath):
        self.version = version
        self.installPath = installPath
        self.addOnsFolderPath = addOnsFolderPath

    def __repr__ (self):
        return 'Archicad {0} ({1})'.format (self.version, self.installPath)


def GetArchicadVersionFromName (name):
    match = re.search (r'archicad\s+(\d+)', name, re.IGNORECASE)
    if match is None:
        return None
    return int (match.group (1))


def GetMarkerFileDepth (folderPath, depth = 0):
    # Returns how deep below folderPath the marker file is, or None.
    try:
        entryNames = os.listdir (folderPath)
    except OSError:
        return None
    if any (entryName.lower () == ADDONS_FOLDER_MARKER_FILE_NAME.lower () for entryName in entryNames):
        return depth
    if depth >= ADDONS_FOLDER_MARKER_MAX_DEPTH:
        return None
    foundDepths = []
    for entryName in entryNames:
        entryPath = os.path.join (folderPath, entryName)
        if os.path.isdir (entryPath) and not os.path.islink (entryPath):
            foundDepth = GetMarkerFileDepth (entryPath, depth + 1)
            if foundDepth is not None:
                foundDepths.append (foundDepth)
    return min (foundDepths) if len (foundDepths) > 0 else None


def NormalizeFolderName (folderName):
    # macOS returns file names in decomposed Unicode form, so accented names
    # must be normalized before comparing them.
    return unicodedata.normalize ('NFC', folderName).casefold ()


def FindAddOnsFolder (installPath):
    # The name of the Add-Ons folder is localized in the language versions of
    # Archicad. A folder with one of the known localized names is used first.
    # Otherwise the folder is identified by the XReadCfg.txt file inside it,
    # as the Graphisoft multi-language add-on guide recommends.
    try:
        entryNames = sorted (os.listdir (installPath))
    except OSError:
        return None
    folderPaths = []
    for entryName in entryNames:
        entryPath = os.path.join (installPath, entryName)
        if os.path.isdir (entryPath) and not entryName.endswith ('.app'):
            folderPaths.append (entryPath)
    knownNames = [NormalizeFolderName (folderName) for folderName in LOCALIZED_ADDONS_FOLDER_NAMES]
    for folderPath in folderPaths:
        if NormalizeFolderName (os.path.basename (folderPath)) in knownNames:
            return folderPath
    # Links are not followed by the marker search, so it cannot wander out
    # of the installation folder.
    bestFolderPath = None
    bestDepth = None
    for folderPath in folderPaths:
        if os.path.islink (folderPath):
            continue
        depth = GetMarkerFileDepth (folderPath)
        if depth is not None and (bestDepth is None or depth < bestDepth):
            bestFolderPath = folderPath
            bestDepth = depth
    return bestFolderPath


def AddInstallationCandidate (installations, name, folderPath):
    version = GetArchicadVersionFromName (name)
    # An application bundle is never an installation folder, even if it
    # happens to contain the Add-Ons folder marker file.
    if version is None or not os.path.isdir (folderPath) or os.path.normpath (folderPath).endswith ('.app'):
        return
    normalizedPath = os.path.normcase (os.path.normpath (folderPath))
    for installation in installations:
        if os.path.normcase (os.path.normpath (installation.installPath)) == normalizedPath:
            return
    addOnsFolderPath = FindAddOnsFolder (folderPath)
    if addOnsFolderPath is None:
        return
    installations.append (ArchicadInstallation (version, folderPath, addOnsFolderPath))


def CollectCandidatesFromUninstallRegistry (installations, winreg):
    uninstallKeyPath = r'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall'
    try:
        with winreg.OpenKey (winreg.HKEY_LOCAL_MACHINE, uninstallKeyPath, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as uninstallKey:
            subKeyCount = winreg.QueryInfoKey (uninstallKey)[0]
            for subKeyIndex in range (subKeyCount):
                try:
                    subKeyName = winreg.EnumKey (uninstallKey, subKeyIndex)
                    with winreg.OpenKey (uninstallKey, subKeyName) as subKey:
                        displayName = winreg.QueryValueEx (subKey, 'DisplayName')[0]
                        if GetArchicadVersionFromName (displayName) is None:
                            continue
                        installLocation = winreg.QueryValueEx (subKey, 'InstallLocation')[0]
                        AddInstallationCandidate (installations, displayName, installLocation)
                except OSError:
                    continue
    except OSError:
        pass


def CollectCandidatesFromVendorRegistry (installations, winreg, keyPath, depth = 0):
    # The GRAPHISOFT registry keys are not documented and their layout changed
    # between Archicad versions, so instead of assuming a structure this walks
    # the vendor key and picks up every string value that points to an existing
    # Archicad installation folder.
    maxDepth = 4
    try:
        with winreg.OpenKey (winreg.HKEY_LOCAL_MACHINE, keyPath, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as key:
            subKeyCount, valueCount = winreg.QueryInfoKey (key)[0:2]
            for valueIndex in range (valueCount):
                try:
                    value = winreg.EnumValue (key, valueIndex)[1]
                except OSError:
                    continue
                if not isinstance (value, str) or GetArchicadVersionFromName (value) is None:
                    continue
                folderPath = value.strip ('"')
                AddInstallationCandidate (installations, os.path.basename (os.path.normpath (folderPath)), folderPath)
            if depth < maxDepth:
                for subKeyIndex in range (subKeyCount):
                    try:
                        subKeyName = winreg.EnumKey (key, subKeyIndex)
                    except OSError:
                        continue
                    CollectCandidatesFromVendorRegistry (installations, winreg, keyPath + '\\' + subKeyName, depth + 1)
    except OSError:
        pass


def CollectCandidatesFromProgramFilesFolders (installations, programFilesFolders):
    for programFilesFolder in programFilesFolders:
        if not os.path.isdir (programFilesFolder):
            continue
        try:
            vendorFolderNames = os.listdir (programFilesFolder)
        except OSError:
            continue
        for vendorFolderName in vendorFolderNames:
            if not vendorFolderName.lower ().startswith ('graphisoft'):
                continue
            vendorFolderPath = os.path.join (programFilesFolder, vendorFolderName)
            if not os.path.isdir (vendorFolderPath):
                continue
            try:
                folderNames = os.listdir (vendorFolderPath)
            except OSError:
                continue
            for folderName in folderNames:
                AddInstallationCandidate (installations, folderName, os.path.join (vendorFolderPath, folderName))


def DetectArchicadInstallationsWin (mockRootPath = None):
    installations = []
    if mockRootPath is None:
        import winreg
        CollectCandidatesFromUninstallRegistry (installations, winreg)
        CollectCandidatesFromVendorRegistry (installations, winreg, r'SOFTWARE\GRAPHISOFT')
        CollectCandidatesFromVendorRegistry (installations, winreg, r'SOFTWARE\GRAPHISOFT SE')
        programFilesFolders = []
        for environmentVariable in ['ProgramW6432', 'ProgramFiles']:
            programFilesFolder = os.environ.get (environmentVariable)
            if programFilesFolder is not None and programFilesFolder not in programFilesFolders:
                programFilesFolders.append (programFilesFolder)
    else:
        programFilesFolders = [mockRootPath]
    CollectCandidatesFromProgramFilesFolders (installations, programFilesFolders)
    return installations


def DetectArchicadInstallationsMac (mockRootPath = None):
    installations = []
    applicationsFolderPath = mockRootPath if mockRootPath is not None else '/Applications'
    if not os.path.isdir (applicationsFolderPath):
        return installations
    foldersToScan = [applicationsFolderPath]
    try:
        applicationsFolderNames = os.listdir (applicationsFolderPath)
    except OSError:
        return installations
    for folderName in applicationsFolderNames:
        folderPath = os.path.join (applicationsFolderPath, folderName)
        if os.path.isdir (folderPath) and not folderName.endswith ('.app'):
            foldersToScan.append (folderPath)
    for folderToScan in foldersToScan:
        try:
            folderNames = os.listdir (folderToScan)
        except OSError:
            continue
        for folderName in folderNames:
            AddInstallationCandidate (installations, folderName, os.path.join (folderToScan, folderName))
    return installations


def DetectArchicadInstallations (mockRootPath = None):
    if IsUsingWindows ():
        installations = DetectArchicadInstallationsWin (mockRootPath)
    elif IsUsingMacOS ():
        installations = DetectArchicadInstallationsMac (mockRootPath)
    elif mockRootPath is not None:
        # Non-Windows/macOS platforms are for testing only: run both scanners
        # on the mocked folder structure, deduplicating across the two lists.
        installations = []
        for installation in DetectArchicadInstallationsWin (mockRootPath) + DetectArchicadInstallationsMac (mockRootPath):
            AddInstallationCandidate (installations, 'Archicad {0}'.format (installation.version), installation.installPath)
    else:
        installations = []
    installations.sort (key = lambda installation: installation.version)
    return installations


def CreateSSLContext ():
    # A PyInstaller-bundled Python ships its own OpenSSL, which does not see
    # the macOS Keychain and has no CA bundle of its own, so HTTPS fails with
    # CERTIFICATE_VERIFY_FAILED. Prefer the OS trust store (truststore, which
    # also honors corporate root certificates), then the certifi bundle, and
    # only then OpenSSL's defaults. Both packages are optional when running
    # from source and are bundled into the released executables.
    try:
        import truststore
        return truststore.SSLContext (ssl.PROTOCOL_TLS_CLIENT)
    except Exception:
        pass
    try:
        import certifi
        return ssl.create_default_context (cafile = certifi.where ())
    except Exception:
        pass
    return ssl.create_default_context ()


SSL_CONTEXT = None


def UrlOpen (request):
    global SSL_CONTEXT
    if SSL_CONTEXT is None:
        SSL_CONTEXT = CreateSSLContext ()
    return urllib.request.urlopen (request, timeout = DOWNLOAD_TIMEOUT_SECONDS, context = SSL_CONTEXT)


# A connection that timed out or was cut off. Not a refused connection or a
# name that does not resolve: being offline does not pass in a few seconds.
TRANSIENT_NETWORK_ERRORS = (TimeoutError, socket.timeout, ConnectionResetError, ConnectionAbortedError, BrokenPipeError)


def IsTransientDownloadError (error):
    """ A server error, a rate limit, a dropped connection or a download that ended early. """
    if isinstance (error, urllib.error.HTTPError):
        return error.code >= 500 or error.code in (408, 429)
    if isinstance (error, urllib.error.URLError):
        return isinstance (error.reason, TRANSIENT_NETWORK_ERRORS)
    return isinstance (error, (IncompleteDownloadError, http.client.HTTPException) + TRANSIENT_NETWORK_ERRORS)


def WithDownloadRetries (download):
    """ Runs download (), and again after each of DOWNLOAD_RETRY_WAITS_SECONDS while it fails transiently. """
    for wait in DOWNLOAD_RETRY_WAITS_SECONDS + (None,):
        try:
            return download ()
        except Exception as error:
            if wait is None or not IsTransientDownloadError (error):
                raise
            if sys.stdout is not None:   # None in the windowed build, which has no console
                try:
                    print ('Download failed ({}), trying again in {} s.'.format (error, wait), flush = True)
                except (OSError, ValueError):
                    pass
            time.sleep (wait)


def DownloadUrl (url):
    def Download ():
        request = urllib.request.Request (url, headers = { 'User-Agent' : USER_AGENT })
        with UrlOpen (request) as response:
            return response.read ()
    return WithDownloadRetries (Download)


def CreateFallbackReleaseInfo ():
    # When the GitHub API is not reachable (rate limited or blocked), fall
    # back to the stable "latest release" download links - the same ones the
    # README links to. Assets are listed for a generous version range; a
    # version without a real asset fails at download time instead of being
    # reported upfront.
    assets = []
    for acVersion in range (25, 40):
        for postfix, extension in [('_Win', '.apx'), ('_Mac', '.zip')]:
            assetName = 'TapirAddOn_AC{0}{1}{2}'.format (acVersion, postfix, extension)
            assets.append ({ 'name' : assetName, 'browser_download_url' : LATEST_RELEASE_DOWNLOAD_URL + assetName })
    return { 'tag_name' : 'latest', 'assets' : assets }


def GetLatestReleaseInfo ():
    try:
        return json.loads (DownloadUrl (LATEST_RELEASE_API_URL))
    except Exception:
        try:
            # Check that the fallback URLs are reachable at all before
            # claiming that a release was found.
            DownloadUrl ('https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest')
        except Exception as e:
            raise InstallerError (GetText ('releaseInfoFailed', e))
        return CreateFallbackReleaseInfo ()


def GetNewestReleaseInfo ():
    # The newest build, beta or release (the Beta channel of Tapir > Settings...).
    # There is no fallback when the GitHub API is not reachable: the download
    # links without it are the latest release's, which may be older than the
    # beta it would replace.
    try:
        releases = json.loads (DownloadUrl (NEWEST_RELEASES_API_URL))
        return max ((release for release in releases if not release.get ('draft') and ParseTapirVersion (release.get ('tag_name')) is not None),
            key = lambda release : ParseTapirVersion (release['tag_name']))
    except Exception as e:
        raise InstallerError (GetText ('releaseInfoFailed', e))


def GetRequestedReleaseInfo (args):
    return GetLatestReleaseInfo () if args.betaVersions is None else GetNewestReleaseInfo ()


def GetPlatformAssetPostfix ():
    return '_Mac' if IsUsingMacOS () else '_Win'


def FindAssetForVersion (releaseInfo, acVersion):
    # Assets are matched the same way as in VersionChecker.cpp: by the
    # AC<version>_<platform> substring of the asset name.
    namePostfix = 'AC{0}{1}'.format (acVersion, GetPlatformAssetPostfix ())
    for asset in releaseInfo.get ('assets', []):
        if namePostfix in asset['name']:
            return asset
    return None


def DownloadAsset (asset, targetFolderPath, progressCallback = None):
    return WithDownloadRetries (lambda: DownloadAssetOnce (asset, targetFolderPath, progressCallback))


def DownloadAssetOnce (asset, targetFolderPath, progressCallback = None):
    targetPath = os.path.join (targetFolderPath, asset['name'])
    request = urllib.request.Request (asset['browser_download_url'], headers = { 'User-Agent' : USER_AGENT })
    with UrlOpen (request) as response:
        totalSize = int (response.headers.get ('Content-Length', 0))
        downloadedSize = 0
        with open (targetPath, 'wb') as targetFile:
            while True:
                chunk = response.read (65536)
                if not chunk:
                    break
                targetFile.write (chunk)
                downloadedSize += len (chunk)
                if progressCallback is not None:
                    progressCallback (downloadedSize, totalSize)
    # A connection that closes early ends the download without an error.
    for expectedSize in [totalSize, asset.get ('size') or 0]:
        if expectedSize > 0 and downloadedSize != expectedSize:
            raise IncompleteDownloadError (GetText ('downloadIncomplete', asset['name'], downloadedSize, expectedSize))
    signature = ASSET_FILE_SIGNATURES.get (os.path.splitext (asset['name'])[1].lower ())
    if signature is not None:
        with open (targetPath, 'rb') as downloadedFile:
            if downloadedFile.read (len (signature)) != signature:
                raise InstallerError (GetText ('downloadNotAddOn', asset['name']))
    return targetPath


def GetStrayTapirAddOnPaths (addOnsFolderPath):
    # Tapir copies from earlier manual installs, placed directly into the
    # Add-Ons folder. They must be removed, otherwise Archicad would try to
    # load the add-on twice.
    strayPaths = []
    try:
        for entryName in os.listdir (addOnsFolderPath):
            if re.match (r'TapirAddOn_.*\.(apx|bundle)$', entryName, re.IGNORECASE):
                strayPaths.append (os.path.join (addOnsFolderPath, entryName))
    except OSError:
        pass
    return strayPaths


def RemovePath (path):
    if os.path.isdir (path) and not os.path.islink (path):
        shutil.rmtree (path)
    elif os.path.lexists (path):
        os.remove (path)


# --automatic: Tapir updates itself, nobody asked for it just now. The installer
# then shows no window and asks for no administrator rights or password: an
# add-on it cannot replace without them stays as it is.
IS_AUTOMATIC = False


def RunShellCommandWithAdminPrivilegesMac (shellCommand):
    if IS_AUTOMATIC:
        raise InstallerError (GetText ('permissionDenied'))
    # Triggers the native macOS authentication dialog. The command is built
    # from shlex-quoted fixed paths only, never from arbitrary user input.
    appleScript = 'do shell script "{0}" with administrator privileges'.format (
        shellCommand.replace ('\\', '\\\\').replace ('"', '\\"'))
    result = subprocess.run (['osascript', '-e', appleScript], capture_output = True, text = True)
    if result.returncode != 0:
        raise InstallerError (GetText ('adminInstallFailed', result.stderr.strip ()))


def InstallAddOnMac (downloadedFilePath, tapirFolderPath, strayPaths):
    try:
        RemovePath (tapirFolderPath)
        for strayPath in strayPaths:
            RemovePath (strayPath)
        os.makedirs (tapirFolderPath)
        # ditto keeps the permission bits and symlinks of the bundle, which
        # zipfile.extractall would drop.
        subprocess.run (['ditto', '-x', '-k', downloadedFilePath, tapirFolderPath], check = True, capture_output = True)
    except (PermissionError, subprocess.CalledProcessError):
        commands = []
        for pathToRemove in [tapirFolderPath] + strayPaths:
            commands.append ('rm -rf {0}'.format (shlex.quote (pathToRemove)))
        commands.append ('mkdir -p {0}'.format (shlex.quote (tapirFolderPath)))
        commands.append ('ditto -x -k {0} {1}'.format (shlex.quote (downloadedFilePath), shlex.quote (tapirFolderPath)))
        RunShellCommandWithAdminPrivilegesMac (' && '.join (commands))


def InstallAddOnWin (downloadedFilePath, tapirFolderPath, strayPaths):
    try:
        RemovePath (tapirFolderPath)
        for strayPath in strayPaths:
            RemovePath (strayPath)
        os.makedirs (tapirFolderPath)
        shutil.copyfile (downloadedFilePath, os.path.join (tapirFolderPath, os.path.basename (downloadedFilePath)))
    except PermissionError:
        # A running Archicad locks the loaded add-on file, which also surfaces
        # as PermissionError.
        raise InstallerError (GetText ('permissionDenied'))
    except OSError as e:
        raise InstallerError (GetText ('installFailed', e))


def InstallAddOn (addOnsFolderPath, downloadedFilePath):
    if not os.path.isdir (addOnsFolderPath):
        raise InstallerError (GetText ('addOnsFolderMissing', addOnsFolderPath))
    tapirFolderPath = os.path.join (addOnsFolderPath, TAPIR_SUBFOLDER_NAME)
    strayPaths = GetStrayTapirAddOnPaths (addOnsFolderPath)
    if IsUsingMacOS ():
        InstallAddOnMac (downloadedFilePath, tapirFolderPath, strayPaths)
    else:
        InstallAddOnWin (downloadedFilePath, tapirFolderPath, strayPaths)


def UninstallAddOn (addOnsFolderPath):
    # Removes the Tapir subfolder and also the stray copies from earlier
    # manual installs, otherwise Archicad would keep loading the add-on.
    tapirFolderPath = os.path.join (addOnsFolderPath, TAPIR_SUBFOLDER_NAME)
    pathsToRemove = [path for path in [tapirFolderPath] + GetStrayTapirAddOnPaths (addOnsFolderPath) if os.path.lexists (path)]
    if len (pathsToRemove) == 0:
        return False
    try:
        for pathToRemove in pathsToRemove:
            RemovePath (pathToRemove)
    except PermissionError:
        if IsUsingMacOS ():
            RunShellCommandWithAdminPrivilegesMac (' && '.join (
                ['rm -rf {0}'.format (shlex.quote (pathToRemove)) for pathToRemove in pathsToRemove]))
        else:
            raise InstallerError (GetText ('permissionDenied'))
    return True


# --- Install for me ------------------------------------------------------------------------------
# Archicad loads the add-ons on its Add-On Manager's list from anywhere, so Tapir is installed for
# one user, without administrator rights, by copying it into the user's own folder and putting it
# on that list. The community test runner loads pull request builds the same way every day
# (tools/community-test-runner/runner_windows.py and runner_macos.py, tested in its tests/). The
# installer is one standard library script built by PyInstaller and cannot import tools/, so the
# runner's functions it needs are copied below. Each one names its twin: keep them identical
# (test_per_user.py compares them with the runner's).

INSTALL_FOR_ME = 'forMe'
INSTALL_FOR_ALL_USERS = 'allUsers'
PER_USER_FOLDER_NAME = 'Tapir'
# Console mode exits with this code when an Archicad has no add-on list yet.
EXIT_CODE_START_ARCHICAD_ONCE = 3
# Up to this version Archicad loads no add-on from 'Include' while the same add-on is on
# 'Disable' at another path: it loads neither (#1150; runner_windows.COLLIDES_UP_TO, which is 28).
# Archicad 29 is not tested yet, so it is treated the same way. From Archicad 30 on, the user's
# copy loads while the Tapir of the Add-Ons folder is on 'Disable' (#1088). On macOS every version
# collides (runner_macos.AddOnList.swap_files).
COLLIDES_UP_TO = 29

ARCHICAD_KEY = r"Software\GRAPHISOFT\Archicad"  # twin: runner_windows.ARCHICAD_KEY
LISTS = ("Include", "Disable")  # twin: runner_windows.LISTS
REG_SZ = 1  # twin: runner_windows.REG_SZ (winreg.REG_SZ, also when winreg is missing)
MANAGER = "Add-On Manager"  # twin: runner_macos.MANAGER
SCHEME = "lan.null2://"  # twin: runner_macos.SCHEME (what Archicad writes for a path on the startup disk)


# Only ASCII characters are percent-encoded: Archicad 25 reads each %XX as one character, so it does not
# find an add-on in a folder like "C:/Users/Ünal" when the Ü is written as the UTF-8 bytes %C3%9C.
def to_url(path):  # twin: runner_windows.to_url
    path = str(path).replace("\\", "/")
    return "lan.flat:///" + "".join(c if ord(c) > 127 else urllib.parse.quote(c, safe="/:") for c in path)


def from_url(url):  # twin: runner_windows.from_url
    return pathlib.Path(urllib.parse.unquote(url.removeprefix("lan.flat:///")))


def is_tapir(path):  # twin: runner_windows.is_tapir
    """A Tapir add-on file, not a backup copy of one ('TapirAddOn_AC26_Win.apx.bak')."""
    name = pathlib.Path(path).name.lower()
    return name.startswith("tapiraddon") and name.endswith((".apx", ".bundle"))


class Registry:  # twin: runner_windows.Registry
    """The few registry operations the add-on list needs; tests replace it with a dict."""

    def subkeys(self, path):
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, path) as key:
                return [winreg.EnumKey(key, i) for i in range(winreg.QueryInfoKey(key)[0])]
        except OSError:
            return []

    def read(self, path):
        """All values of a key as {name: [value, kind]}; {} when the key is missing."""
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, path) as key:
                values = {}
                for i in range(winreg.QueryInfoKey(key)[1]):
                    name, value, kind = winreg.EnumValue(key, i)
                    values[name] = [value, kind]
                return values
        except OSError:
            return {}

    def write(self, path, values):
        """Replaces every value of the key with exactly these."""
        with winreg.CreateKeyEx(winreg.HKEY_CURRENT_USER, path, 0, winreg.KEY_ALL_ACCESS) as key:
            for name in list(self.read(path)):
                winreg.DeleteValue(key, name)
            for name, (value, kind) in values.items():
                winreg.SetValueEx(key, name, 0, kind, value)


def manager_key(registry, version):  # twin: runner_windows.manager_key
    """The Add-On Manager key of this Archicad version (the one with the longest add-on list, if several)."""
    # Not by case: Archicad 25 names its key "ARCHICAD 25.0.0 GER R1", which Windows reads either way.
    names = [n for n in registry.subkeys(ARCHICAD_KEY) if n.lower().startswith(f"archicad {version}.")]
    keys = [f"{ARCHICAD_KEY}\\{n}\\Add-On Manager" for n in names]
    keys = [k for k in keys if registry.read(k + "\\Include") or registry.read(k)]
    return max(keys, key=lambda k: len(registry.read(k + "\\Include")), default=None)


def entries(values):  # twin: runner_windows.entries
    return [v for n, (v, _) in sorted(values.items(), key=lambda kv: _number(kv[0])) if n.startswith("#")]


def _number(name):  # twin: runner_windows._number
    match = re.match(r"#(\d+)\.", name)
    return int(match.group(1)) if match else 0


def numbered(kind, urls):  # twin: runner_windows.numbered
    values = {f"{kind} Number": [str(len(urls)), REG_SZ]}
    values.update({f"#{i}.": [url, REG_SZ] for i, url in enumerate(urls, 1)})
    return values


def to_url_mac(path):  # twin: runner_macos.to_url
    return SCHEME + urllib.parse.quote(str(path), safe="/")


def from_url_mac(url):  # twin: runner_macos.from_url
    return pathlib.Path(urllib.parse.unquote(re.sub(r"^lan\.\w+://", "", url)))


class Preferences:  # twin: runner_macos.Preferences
    """Archicad's preferences domains, through 'defaults'; tests replace it with a dict."""

    def __init__(self, folder=None):
        self.folder = folder or pathlib.Path.home() / "Library" / "Preferences"

    def domains(self):
        return sorted(p.stem for p in self.folder.glob("com.graphisoft.*.plist"))

    def read(self, domain):
        """The whole domain; {} when it does not exist."""
        out = subprocess.run(["defaults", "export", domain, "-"], capture_output=True, timeout=60)
        return plistlib.loads(out.stdout) if out.returncode == 0 and out.stdout else {}

    def write(self, domain, key, value):
        """Replaces one top-level value of the domain."""
        subprocess.run(["defaults", "write", domain, key, plistlib.dumps(value).decode("utf-8")],
                       check=True, capture_output=True, timeout=60)


def manager_domain(prefs, version):  # twin: runner_macos.manager_domain
    """The preferences domain with this Archicad version's Add-On Manager (the one with the longest add-on
    list, if several). Not 'com.graphisoft.startup-ARM.AC-ARM 29.0.0 INT v1', which the start-up writes."""
    names = [d for d in prefs.domains() if re.fullmatch(rf"com\.graphisoft\.AC[^ .]* {version}\..*", d)]
    managers = {d: prefs.read(d).get(MANAGER) for d in names}
    managers = {d: m for d, m in managers.items() if isinstance(m, dict)}
    return max(managers, key=lambda d: len(managers[d].get("Include", {})), default=None)


def entries_mac(values):  # twin: runner_macos.entries
    numbered_names = [n for n in values if re.fullmatch(r"#\d+\.", n)]
    return [values[n] for n in sorted(numbered_names, key=lambda n: int(n[1:-1]))]


def numbered_mac(kind, urls):  # twin: runner_macos.numbered
    return {f"{kind} Number": len(urls), **{f"#{i}.": url for i, url in enumerate(urls, 1)}}


class AddOnListWin:
    # Archicad's add-on lists in the user's registry: the Include and Disable
    # subkeys of the Add-On Manager key of the version.
    def __init__ (self, registry = None):
        self.registry = registry if registry is not None else Registry ()

    def Find (self, version):
        return manager_key (self.registry, str (version))

    def Read (self, location):
        return { kind : self.registry.read (location + '\\' + kind) for kind in LISTS }

    def Write (self, location, include, disable):
        self.registry.write (location + '\\Include', numbered ('Include', include))
        self.registry.write (location + '\\Disable', numbered ('Disable', disable))

    def Entries (self, values):
        return entries (values)

    def ToUrl (self, path):
        return to_url (path)

    def FromUrl (self, url):
        return from_url (url)


class AddOnListMac:
    # Archicad's add-on lists in the user's preferences: Include and Disable
    # of the Add-On Manager value of the version's domain, through defaults.
    def __init__ (self, prefs = None):
        self.prefs = prefs if prefs is not None else Preferences ()

    def Find (self, version):
        return manager_domain (self.prefs, str (version))

    def Read (self, location):
        manager = self.prefs.read (location).get (MANAGER, {})
        return { kind : manager.get (kind, {}) for kind in LISTS }

    def Write (self, location, include, disable):
        # Every other setting of the Add-On Manager stays as it is.
        manager = self.prefs.read (location).get (MANAGER, {})
        self.prefs.write (location, MANAGER, dict (manager, Include = numbered_mac ('Include', include), Disable = numbered_mac ('Disable', disable)))

    def Entries (self, values):
        return entries_mac (values)

    def ToUrl (self, path):
        return to_url_mac (path)

    def FromUrl (self, url):
        return from_url_mac (url)


def CreateAddOnList ():
    return AddOnListMac () if IsUsingMacOS () else AddOnListWin ()


class ArchicadRunningError (InstallerError):
    pass


class ArchicadNotStartedError (InstallerError):
    # The Archicad has no add-on list yet: Archicad creates it on its first start.
    pass


class AllUsersTapirError (InstallerError):
    # A Tapir installed for all users keeps the user's own copy from loading.
    pass


def GetPerUserFolderPath ():
    if IsUsingMacOS ():
        return os.path.join (os.path.expanduser ('~'), 'Library', 'Application Support', PER_USER_FOLDER_NAME)
    localAppDataPath = os.environ.get ('LOCALAPPDATA') or os.path.join (os.path.expanduser ('~'), 'AppData', 'Local')
    return os.path.join (localAppDataPath, PER_USER_FOLDER_NAME)


def GetPerUserAddOnPath (version):
    # The name Archicad expects, as the release assets have it.
    addOnName = 'TapirAddOn_AC{0}_Mac.bundle' if IsUsingMacOS () else 'TapirAddOn_AC{0}_Win.apx'
    return os.path.join (GetPerUserFolderPath (), 'AC{0}'.format (version), addOnName.format (version))


def GetAddOnListBackupPath (version):
    return os.path.join (GetPerUserFolderPath (), 'addon-list-backup-AC{0}.json'.format (version))


def ReadAddOnListBackup (version):
    try:
        with open (GetAddOnListBackupPath (version), 'r', encoding = 'utf-8') as backupFile:
            backup = json.load (backupFile)
        return backup if isinstance (backup, dict) else None
    except (OSError, ValueError):
        return None


def GetAllUsersTapirPaths (addOnsFolderPath):
    # Every Tapir in the Add-Ons folder, which Archicad loads for every user
    # (as runner_windows.AddOnList.install finds them).
    if addOnsFolderPath is None or not os.path.isdir (addOnsFolderPath):
        return []
    return sorted (str (path) for path in pathlib.Path (addOnsFolderPath).rglob ('TapirAddOn*') if is_tapir (path))


def CollidesWithAllUsersTapir (version):
    return IsUsingMacOS () or version <= COLLIDES_UP_TO


def IsRunningAsAdministratorWin ():
    # Whether this process runs elevated. Always False on macOS, which asks
    # for the administrator password per command instead.
    if not IsUsingWindows ():
        return False
    try:
        import ctypes
        return bool (ctypes.windll.shell32.IsUserAnAdmin ())
    except Exception:
        return False


def GetOwnCommandLine (arguments):
    # The program and the arguments that start this installer again.
    if getattr (sys, 'frozen', False):
        return sys.executable, list (arguments)
    return sys.executable, [os.path.abspath (sys.argv[0])] + list (arguments)


def GetArgumentsForAllUsers (arguments):
    return [argument for argument in arguments if argument not in ['--forMe', '--allUsers']] + ['--allUsers']


def StartAsAdministratorWin (arguments):
    # Starts this installer again with the administrator (UAC) prompt.
    # Raises InstallerError when it was not started, also when the prompt
    # was declined.
    import ctypes
    import ctypes.wintypes
    program, programArguments = GetOwnCommandLine (arguments)
    shell32 = ctypes.WinDLL ('shell32', use_last_error = True)
    shell32.ShellExecuteW.argtypes = [ctypes.wintypes.HWND, ctypes.wintypes.LPCWSTR, ctypes.wintypes.LPCWSTR, ctypes.wintypes.LPCWSTR,
        ctypes.wintypes.LPCWSTR, ctypes.c_int]
    shell32.ShellExecuteW.restype = ctypes.c_void_p
    SW_SHOWNORMAL = 1
    result = shell32.ShellExecuteW (None, 'runas', program, subprocess.list2cmdline (programArguments), None, SW_SHOWNORMAL) or 0
    # A value above 32 means success.
    if result <= 32:
        raise InstallerError (GetText ('elevationFailed', ctypes.get_last_error () or result))


def NeedsAdministratorToReplaceWin (addOnFilePath):
    # Whether the user cannot replace the add-on of update mode: its folder
    # takes no new file (the probe file the Add-On uses too), or the file is
    # read-only. A path that is not there is left to update mode to report.
    addOnFilePath = os.path.normpath (os.path.abspath (addOnFilePath))
    if not os.path.isfile (addOnFilePath):
        return False
    probePath = os.path.join (os.path.dirname (addOnFilePath), '.TapirWriteCheck_{0}'.format (os.getpid ()))
    try:
        os.close (os.open (probePath, os.O_WRONLY | os.O_CREAT | os.O_EXCL))
        os.remove (probePath)
    except PermissionError:
        return True
    except OSError:
        return False
    return not os.access (addOnFilePath, os.W_OK)


def GetRunningProcessPathsWin ():
    # The executable paths of the processes this user can see.
    import ctypes
    import ctypes.wintypes
    PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
    kernel32 = ctypes.WinDLL ('kernel32', use_last_error = True)
    kernel32.K32EnumProcesses.argtypes = [ctypes.POINTER (ctypes.wintypes.DWORD), ctypes.wintypes.DWORD, ctypes.POINTER (ctypes.wintypes.DWORD)]
    kernel32.K32EnumProcesses.restype = ctypes.wintypes.BOOL
    kernel32.OpenProcess.argtypes = [ctypes.wintypes.DWORD, ctypes.wintypes.BOOL, ctypes.wintypes.DWORD]
    kernel32.OpenProcess.restype = ctypes.wintypes.HANDLE
    kernel32.QueryFullProcessImageNameW.argtypes = [ctypes.wintypes.HANDLE, ctypes.wintypes.DWORD, ctypes.wintypes.LPWSTR, ctypes.POINTER (ctypes.wintypes.DWORD)]
    kernel32.QueryFullProcessImageNameW.restype = ctypes.wintypes.BOOL
    kernel32.CloseHandle.argtypes = [ctypes.wintypes.HANDLE]
    processCount = 4096
    while True:
        processIds = (ctypes.wintypes.DWORD * processCount) ()
        neededSize = ctypes.wintypes.DWORD ()
        if not kernel32.K32EnumProcesses (processIds, ctypes.sizeof (processIds), ctypes.byref (neededSize)):
            return []
        if neededSize.value < ctypes.sizeof (processIds):
            break
        processCount *= 2
    paths = []
    for processId in processIds[:neededSize.value // ctypes.sizeof (ctypes.wintypes.DWORD)]:
        processHandle = kernel32.OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, False, processId)
        if not processHandle:
            continue
        try:
            pathLength = ctypes.wintypes.DWORD (32768)
            pathBuffer = ctypes.create_unicode_buffer (pathLength.value)
            if kernel32.QueryFullProcessImageNameW (processHandle, 0, pathBuffer, ctypes.byref (pathLength)):
                paths.append (pathBuffer.value)
        finally:
            kernel32.CloseHandle (processHandle)
    return paths


def GetRunningProcessPathsMac ():
    # The executable paths of the running processes (runner_macos.processes).
    result = subprocess.run (['ps', '-axo', 'comm='], capture_output = True, text = True, timeout = 60)
    return [line.strip () for line in result.stdout.splitlines () if line.strip ()]


def IsArchicadRunning (installation):
    # Whether the Archicad of this installation runs: on Windows its
    # Archicad.exe, on macOS the program in its .app bundle.
    try:
        if IsUsingWindows ():
            processPaths = GetRunningProcessPathsWin ()
        elif IsUsingMacOS ():
            processPaths = GetRunningProcessPathsMac ()
        else:
            return False
    except Exception:
        return False
    installPath = os.path.normcase (os.path.normpath (installation.installPath)) + os.sep
    for processPath in processPaths:
        normalizedPath = os.path.normcase (os.path.normpath (processPath))
        if not normalizedPath.startswith (installPath):
            continue
        if IsUsingMacOS ():
            if '.app/contents/macos/' in processPath.lower () and os.path.basename (processPath).lower () == 'archicad':
                return True
        elif os.path.basename (normalizedPath) == 'archicad.exe':
            return True
    return False


def CheckCanInstallForMe ():
    # The add-on list of an elevated process is the administrator account's,
    # which may not be the user's: a "for me" install must run as the user.
    if IsRunningAsAdministratorWin ():
        raise InstallerError (GetText ('forMeElevated'))


def CopyAddOnForMe (downloadedFilePath, targetPath):
    # Replaces the user's add-on with the downloaded one. The new copy is
    # made next to it first, so a failure leaves the old one in place.
    targetFolderPath = os.path.dirname (targetPath)
    try:
        os.makedirs (targetFolderPath, exist_ok = True)
        if IsUsingMacOS ():
            extractFolderPath = tempfile.mkdtemp (prefix = '.TapirInstaller_', dir = targetFolderPath)
            try:
                result = subprocess.run (['ditto', '-x', '-k', downloadedFilePath, extractFolderPath], capture_output = True, text = True)
                if result.returncode != 0:
                    raise InstallerError (GetText ('extractFailed', os.path.basename (downloadedFilePath), result.stderr.strip ()))
                bundleNames = [entryName for entryName in os.listdir (extractFolderPath) if entryName.lower ().endswith ('.bundle')]
                if len (bundleNames) != 1:
                    raise InstallerError (GetText ('notOneBundle', os.path.basename (downloadedFilePath)))
                RemovePath (targetPath)
                os.rename (os.path.join (extractFolderPath, bundleNames[0]), targetPath)
            finally:
                shutil.rmtree (extractFolderPath, ignore_errors = True)
        else:
            newFilePath = GetNewAddOnPath (targetPath)
            shutil.copyfile (downloadedFilePath, newFilePath)
            os.replace (newFilePath, targetPath)
    except PermissionError:
        RemovePathQuietly (GetNewAddOnPath (targetPath))
        raise InstallerError (GetText ('permissionDenied'))
    except OSError as e:
        RemovePathQuietly (GetNewAddOnPath (targetPath))
        raise InstallerError (GetText ('installFailed', e))


def AddToAddOnList (addOnList, location, version, targetPath, allUsersTapirPaths):
    # Puts the user's add-on on Include in place of every other Tapir, takes
    # it off Disable, and puts the Tapirs of the Add-Ons folder on Disable
    # (as runner_windows.AddOnList.install does). Every other entry stays as
    # it was. The lists as they were before the first install, and the
    # entries the installer put on Disable, are saved first: uninstall takes
    # off exactly those.
    saved = addOnList.Read (location)
    previousBackup = ReadAddOnListBackup (version)
    targetUrl = addOnList.ToUrl (targetPath)
    target = addOnList.FromUrl (targetUrl)
    include = [url for url in addOnList.Entries (saved['Include']) if not is_tapir (addOnList.FromUrl (url))] + [targetUrl]
    disable = [url for url in addOnList.Entries (saved['Disable']) if addOnList.FromUrl (url) != target]
    addedToDisable = [addOnList.ToUrl (path) for path in allUsersTapirPaths if addOnList.ToUrl (path) not in disable]
    disable += addedToDisable
    if previousBackup is not None and previousBackup.get ('location') == location:
        lists = previousBackup.get ('lists', saved)
        addedToDisable = sorted (set (previousBackup.get ('addedToDisable', [])) | set (addedToDisable))
    else:
        lists = saved
    backup = { 'location' : location, 'lists' : lists, 'addedToDisable' : addedToDisable }
    backupPath = GetAddOnListBackupPath (version)
    os.makedirs (os.path.dirname (backupPath), exist_ok = True)
    with open (backupPath, 'w', encoding = 'utf-8') as backupFile:
        json.dump (backup, backupFile, indent = 1)
    addOnList.Write (location, include, disable)


def InstallAddOnForMe (installation, downloadedFilePath, addOnList = None):
    """Installs the downloaded add-on for the user who runs the installer;
    without downloadedFilePath it keeps the user's add-on as it is and only
    puts it on the add-on list. Returns the path of the user's add-on, or
    raises InstallerError:
    AllUsersTapirError when a Tapir of the Add-Ons folder keeps it from
    loading, ArchicadRunningError while the Archicad runs (nothing is
    written then) and ArchicadNotStartedError when the Archicad has no
    add-on list yet (the add-on is copied then)."""
    CheckCanInstallForMe ()
    version = installation.version
    targetPath = GetPerUserAddOnPath (version)
    allUsersTapirPaths = GetAllUsersTapirPaths (installation.addOnsFolderPath)
    if len (allUsersTapirPaths) > 0 and CollidesWithAllUsersTapir (version):
        raise AllUsersTapirError (GetText ('installedForAllUsersAlready', version))
    # Archicad writes its list back when it quits, over any change, and
    # keeps its loaded add-on file locked on Windows.
    if IsArchicadRunning (installation):
        raise ArchicadRunningError (GetText ('closeArchicad', version))
    if downloadedFilePath is not None:
        CopyAddOnForMe (downloadedFilePath, targetPath)
    if addOnList is None:
        addOnList = CreateAddOnList ()
    location = addOnList.Find (version)
    if location is None:
        raise ArchicadNotStartedError (GetText ('startArchicadOnce', version))
    AddToAddOnList (addOnList, location, version, targetPath, allUsersTapirPaths)
    return targetPath


def RemoveEmptyFolder (folderPath):
    try:
        os.rmdir (folderPath)
    except OSError:
        pass


def UninstallAddOnForMe (installation, addOnList = None):
    """Removes the user's add-on of this Archicad and takes the entries the
    installer made off its add-on list. Returns whether anything was
    removed; raises ArchicadRunningError, and changes nothing, while the
    Archicad runs and there is something to remove."""
    CheckCanInstallForMe ()
    version = installation.version
    targetPath = GetPerUserAddOnPath (version)
    backup = ReadAddOnListBackup (version)
    if addOnList is None:
        addOnList = CreateAddOnList ()
    location = addOnList.Find (version)
    newLists = None
    if location is not None:
        lists = addOnList.Read (location)
        target = addOnList.FromUrl (addOnList.ToUrl (targetPath))
        addedToDisable = set (backup.get ('addedToDisable', [])) if backup is not None else set ()
        include = addOnList.Entries (lists['Include'])
        disable = addOnList.Entries (lists['Disable'])
        newInclude = [url for url in include if addOnList.FromUrl (url) != target]
        newDisable = [url for url in disable if addOnList.FromUrl (url) != target and url not in addedToDisable]
        if newInclude != include or newDisable != disable:
            newLists = (newInclude, newDisable)
    if newLists is None and not os.path.lexists (targetPath):
        RemovePathQuietly (GetAddOnListBackupPath (version))
        return False
    if IsArchicadRunning (installation):
        raise ArchicadRunningError (GetText ('closeArchicadToUninstall', version))
    if newLists is not None:
        addOnList.Write (location, newLists[0], newLists[1])
    try:
        RemovePath (targetPath)
    except PermissionError:
        raise InstallerError (GetText ('permissionDenied'))
    RemovePathQuietly (GetAddOnListBackupPath (version))
    RemoveEmptyFolder (os.path.dirname (targetPath))
    RemoveEmptyFolder (GetPerUserFolderPath ())
    return True


def UninstallTapir (installation, installMode, addOnList = None):
    """Removes the user's Tapir of this Archicad and the one installed for
    all users. "For me" removes the one for all users too when the user may
    (on macOS after the administrator password, as before), and otherwise
    says that it is left. Returns whether anything was removed."""
    if installMode == INSTALL_FOR_ME:
        isRemoved = UninstallAddOnForMe (installation, addOnList)
        if IsTapirInstalled (installation.addOnsFolderPath):
            try:
                isRemoved = UninstallAddOn (installation.addOnsFolderPath) or isRemoved
            except InstallerError:
                raise InstallerError (GetText ('allUsersCopyLeft', installation.version))
        return isRemoved
    # An elevated process would change the administrator's add-on list.
    isRemoved = False
    if not IsRunningAsAdministratorWin ():
        isRemoved = UninstallAddOnForMe (installation, addOnList)
    return UninstallAddOn (installation.addOnsFolderPath) or isRemoved


def GetInstallMode (args):
    # "For me" unless --allUsers or --addOnsFolder (an explicit Add-Ons folder)
    # is given. Detection under --mockRoot (for testing) installs into the
    # mocked Add-Ons folders. An installer that already runs as administrator
    # (as the one built with PyInstaller's --uac-admin) installs for all users
    # by default, as it did before: "for me" refuses to run elevated.
    if args.forMe and args.allUsers:
        raise InstallerError (GetText ('forMeAndAllUsers'))
    if args.addOnsFolderPath is not None or args.allUsers:
        return INSTALL_FOR_ALL_USERS
    if args.forMe:
        return INSTALL_FOR_ME
    if args.mockRootPath is not None or IsRunningAsAdministratorWin ():
        return INSTALL_FOR_ALL_USERS
    return INSTALL_FOR_ME


def NeedsAdministratorForAllUsers (args):
    # Whether "for all users" must first start the installer again as
    # administrator: on Windows, unless it runs elevated already. An explicit
    # Add-Ons folder, a mocked detection and a dry run go on as they are.
    return (IsUsingWindows () and not IsRunningAsAdministratorWin () and not args.dryRun
        and args.addOnsFolderPath is None and args.mockRootPath is None)


def GetInstalledAddOnPath (installation):
    # The add-on of this Archicad: the user's own one first.
    perUserAddOnPath = GetPerUserAddOnPath (installation.version)
    if os.path.lexists (perUserAddOnPath):
        return perUserAddOnPath
    return None


def GetUpToDateTapirPath (installation, releaseInfo, installMode):
    # The Tapir that the install would replace, when it is the release's own
    # version already, else None. For all users only a Tapir in the Tapir
    # subfolder counts, with no copy of an earlier manual install beside it,
    # which installing would remove.
    latest = ParseTapirVersion (releaseInfo.get ('tag_name'))
    if latest is None:
        return None
    if installMode == INSTALL_FOR_ME:
        addOnPath = GetInstalledAddOnPath (installation)
        return addOnPath if addOnPath is not None and ParseTapirVersion (ReadAddOnVersion (addOnPath)) == latest else None
    if len (GetStrayTapirAddOnPaths (installation.addOnsFolderPath)) > 0:
        return None
    tapirFolderPath = os.path.join (installation.addOnsFolderPath, TAPIR_SUBFOLDER_NAME)
    addOnPaths = GetStrayTapirAddOnPaths (tapirFolderPath)
    if len (addOnPaths) != 1 or ParseTapirVersion (ReadAddOnVersion (addOnPaths[0])) != latest:
        return None
    return tapirFolderPath


def KeepUpToDateAddOn (installation, releaseInfo, upToDatePath, dryRun, installMode = INSTALL_FOR_ALL_USERS):
    """Downloads nothing for a Tapir that is the release's version already,
    so a scheduled run of the installer fetches no file until a new release
    is out. The user's own Tapir is put on the add-on list again, in case it
    was taken off. Returns a human readable status string, or raises
    InstallerError."""
    if installMode == INSTALL_FOR_ME and not dryRun:
        InstallAddOnForMe (installation, None)
    return GetText ('alreadyUpToDate', GetReleaseVersionText (releaseInfo['tag_name']), installation.version, upToDatePath)


def DownloadAndInstallAddOn (installation, releaseInfo, dryRun, progressCallback = None, installMode = INSTALL_FOR_ALL_USERS):
    """Returns a human readable status string, or raises InstallerError."""
    asset = FindAssetForVersion (releaseInfo, installation.version)
    if asset is None:
        raise InstallerError (GetText ('noAddOnForVersion', installation.version, releaseInfo.get ('tag_name', '?')))
    downloadFolderPath = tempfile.mkdtemp (prefix = 'TapirInstaller_')
    try:
        downloadedFilePath = DownloadAsset (asset, downloadFolderPath, progressCallback)
        if installMode == INSTALL_FOR_ME:
            if dryRun:
                return GetText ('wouldInstallForMe', asset['name'], GetPerUserAddOnPath (installation.version))
            return GetText ('installedForMe', asset['name'], InstallAddOnForMe (installation, downloadedFilePath))
        if dryRun:
            return GetText ('wouldInstall', asset['name'], os.path.join (installation.addOnsFolderPath, TAPIR_SUBFOLDER_NAME))
        InstallAddOn (installation.addOnsFolderPath, downloadedFilePath)
        return GetText ('installed', asset['name'], os.path.join (installation.addOnsFolderPath, TAPIR_SUBFOLDER_NAME))
    finally:
        shutil.rmtree (downloadFolderPath, ignore_errors = True)


def GetRequestedVersions (args):
    if args.versions is None:
        return None
    try:
        return [int (version) for version in args.versions.split (',')]
    except ValueError:
        raise InstallerError (GetText ('invalidVersions', args.versions))


def GetTargetInstallations (args):
    requestedVersions = GetRequestedVersions (args)
    if args.addOnsFolderPath is not None:
        if requestedVersions is None or len (requestedVersions) != 1:
            raise InstallerError (GetText ('addOnsFolderNeedsOneVersion'))
        return [ArchicadInstallation (requestedVersions[0], os.path.dirname (os.path.normpath (args.addOnsFolderPath)), args.addOnsFolderPath)]
    installations = DetectArchicadInstallations (args.mockRootPath)
    if requestedVersions is not None:
        installations = [installation for installation in installations if installation.version in requestedVersions]
        detectedVersions = [installation.version for installation in installations]
        for requestedVersion in requestedVersions:
            if requestedVersion not in detectedVersions:
                raise InstallerError (GetText ('archicadVersionNotFound', requestedVersion))
    return installations


class AddOnUpdateTarget:
    # The add-on that update mode replaces, and the Archicad that runs it.
    def __init__ (self, version, addOnFilePath, archicadPort = None, archicadPid = None, restartArchicad = True,
            waitForArchicadExit = False, pendingMarkerPath = None, includeBetas = False):
        self.version = version
        # Replaced with the newest build, beta or release (--betaVersions).
        self.includeBetas = includeBetas
        self.addOnFilePath = addOnFilePath
        self.archicadPort = archicadPort
        self.archicadPid = archicadPid
        self.restartArchicad = restartArchicad
        # Waiting mode: Archicad keeps running, the add-on is replaced once
        # the process archicadPid has exited, and Archicad is not started
        # again. pendingMarkerPath is the marker file the Add-On wrote for
        # the pending update; it is deleted when the update ended.
        self.waitForArchicadExit = waitForArchicadExit
        self.pendingMarkerPath = pendingMarkerPath
        # Windows: the administrator prompt that replacing the add-on needs
        # was declined (Main), so a waiting update stops at once.
        self.administratorDeclined = False
        # Once Archicad quit, the port and the process id no longer belong to
        # the Archicad to quit (a restarted one has a new process id), so the
        # update cannot be repeated with this target.
        self.archicadWasQuit = False


def IsUpdateMode (args):
    # The Archicad options alone also mean update mode, so that update mode
    # reports them as an error instead of an install silently ignoring them.
    return (args.addOnFilePath is not None or args.archicadPort is not None or args.archicadPid is not None
        or args.waitForArchicadExit or args.pendingMarkerPath is not None)


def FindAddOnOnMappedDriveWin (addOnFilePath):
    # The installer runs as administrator, and an administrator process does
    # not see the drive letters that the user mapped to network folders. The
    # network folder of a persistent mapping is in the user's registry, so the
    # add-on is updated through that.
    drive, pathOnDrive = os.path.splitdrive (addOnFilePath)
    if os.path.lexists (addOnFilePath) or re.match (r'[A-Za-z]:$', drive) is None or os.path.exists (drive + os.sep):
        return addOnFilePath
    networkFilePath = None
    try:
        import winreg
        with winreg.OpenKey (winreg.HKEY_CURRENT_USER, 'Network\\' + drive[0]) as key:
            networkFilePath = winreg.QueryValueEx (key, 'RemotePath')[0].rstrip ('\\') + pathOnDrive
    except OSError:
        pass
    if networkFilePath is None or not os.path.lexists (networkFilePath):
        raise InstallerError (GetText ('mappedDrive', drive, addOnFilePath, MANUAL_INSTALL_URL))
    return networkFilePath


def GetUpdateTarget (args):
    if args.addOnFilePath is None:
        raise InstallerError (GetText ('portAndPidNeedAddOnFile'))
    if args.addOnsFolderPath is not None or args.uninstall or args.mockRootPath is not None:
        raise InstallerError (GetText ('addOnFileCannotBeCombined'))
    requestedVersions = GetRequestedVersions (args)
    if requestedVersions is None or len (requestedVersions) != 1:
        raise InstallerError (GetText ('addOnFileNeedsOneVersion'))
    if args.waitForArchicadExit and args.archicadPid is None:
        raise InstallerError (GetText ('waitNeedsPid'))
    if args.pendingMarkerPath is not None and not args.waitForArchicadExit:
        raise InstallerError (GetText ('pendingMarkerNeedsWait'))
    if args.archicadPid is not None and args.archicadPort is None and not args.waitForArchicadExit:
        raise InstallerError (GetText ('pidNeedsPort'))
    if args.archicadPort is not None and not 0 < args.archicadPort < 65536:
        raise InstallerError (GetText ('invalidPort', args.archicadPort))
    if args.archicadPid is not None and args.archicadPid <= 0:
        raise InstallerError (GetText ('invalidPid', args.archicadPid))
    if args.addOnFilePath == '':
        raise InstallerError (GetText ('addOnFileNeedsPath'))
    # normpath also drops a trailing separator, which would put the
    # temporary copy of a bundle inside the bundle.
    addOnFilePath = os.path.normpath (os.path.abspath (args.addOnFilePath))
    if IsUsingWindows ():
        addOnFilePath = FindAddOnOnMappedDriveWin (addOnFilePath)
    if not os.path.lexists (addOnFilePath):
        raise InstallerError (GetText ('addOnToUpdateNotFound', addOnFilePath))
    # The installer runs as administrator on Windows, so it must not replace
    # anything else than an add-on by mistake.
    if IsUsingMacOS ():
        if not os.path.isdir (addOnFilePath) or not addOnFilePath.lower ().endswith ('.bundle'):
            raise InstallerError (GetText ('notAnAddOnBundle', addOnFilePath))
    elif os.path.isdir (addOnFilePath) or not addOnFilePath.lower ().endswith ('.apx'):
        raise InstallerError (GetText ('notAnAddOnFile', addOnFilePath))
    updateTarget = AddOnUpdateTarget (requestedVersions[0], addOnFilePath, args.archicadPort, args.archicadPid, not args.noRestart,
        args.waitForArchicadExit, args.pendingMarkerPath, args.betaVersions is not None)
    updateTarget.administratorDeclined = getattr (args, 'administratorDeclined', False)
    return updateTarget


def GetUpdateLockFilePath (archicadPort):
    # The lock file of the legacy update script, so that an update by the
    # installer and one by the script exclude each other too.
    return os.path.join (tempfile.gettempdir (), 'TapirUpdate_{0}.lock'.format (archicadPort))


def WriteLockState (lockFile, state):
    # The state only picks the text of another update, so failing is
    # harmless and never stops the update.
    try:
        os.lseek (lockFile, LOCK_STATE_OFFSET, os.SEEK_SET)
        os.write (lockFile, state)
    except Exception:
        pass


def ReadLockState (lockFile):
    # Never reads the locked first byte. Returns None if the state cannot be
    # read.
    try:
        os.lseek (lockFile, LOCK_STATE_OFFSET, os.SEEK_SET)
        return os.read (lockFile, len (LOCK_STATE_WAITING_FOR_QUIT))
    except Exception:
        return None


def LockUpdateLockFile (lockFile):
    # Returns whether the lock was taken: False if the file cannot be locked,
    # then the update goes on unlocked. Raises UpdateRunningError if another
    # update still holds the lock after the wait. The system releases the
    # lock when the process ends, also when it is killed.
    deadline = time.monotonic () + UPDATE_LOCK_WAIT_SECONDS
    while True:
        try:
            if os.name == 'nt':
                # Locks the byte at the file position, which is the first one:
                # the state is only read once the wait has ended.
                import msvcrt
                msvcrt.locking (lockFile, msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock (lockFile, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return True
        # Another update holds the lock (msvcrt raises EACCES then).
        except (BlockingIOError, PermissionError):
            if time.monotonic () >= deadline:
                # Anything but an exact 'quitting' (an empty, cut off or
                # unreadable state) gets the text that does not ask to quit.
                isWaitingForQuit = ReadLockState (lockFile) == LOCK_STATE_WAITING_FOR_QUIT
                raise UpdateRunningError (GetText ('updateWaitingForQuit' if isWaitingForQuit else 'updateRunning'))
        except OSError:
            return False
        time.sleep (0.2)


@contextlib.contextmanager
def UpdateLock (updateTarget, dryRun, isForReplacement = False):
    # One update per Archicad: the Add-On starts a new update also while one
    # runs, and both would quit Archicad, replace the add-on and start
    # Archicad again. Held from before Archicad is contacted until it was
    # started again. The file is not deleted, as another update may have
    # opened it already. If the file cannot be used, the update goes on
    # unlocked. A dry run touches nothing, so it takes no lock. Yields the
    # function that tells other updates whether this one waits for Archicad
    # to quit (see QuitArchicadAndWait); without the lock it does nothing.
    # The waiting mode takes the lock only for the replacement (UpdateAddOn),
    # not while it waits for Archicad to close.
    if dryRun or updateTarget.archicadPort is None or (updateTarget.waitForArchicadExit and not isForReplacement):
        yield lambda isWaiting : None
        return
    try:
        lockFile = os.open (GetUpdateLockFilePath (updateTarget.archicadPort), os.O_RDWR | os.O_CREAT)
    except OSError:
        lockFile = None
    try:
        isLocked = lockFile is not None and LockUpdateLockFile (lockFile)

        def SetWaitingForQuit (isWaiting):
            if isLocked:
                WriteLockState (lockFile, LOCK_STATE_WAITING_FOR_QUIT if isWaiting else LOCK_STATE_UPDATING)

        # Also overwrites the state of an update that was killed while it
        # waited.
        SetWaitingForQuit (False)
        yield SetWaitingForQuit
    finally:
        if lockFile is not None:
            os.close (lockFile)


def GetTapirCommandRequestData (commandName):
    requestData = {
        'command' : 'API.ExecuteAddOnCommand',
        'parameters' : {
            'addOnCommandId' : { 'commandNamespace' : 'TapirCommand', 'commandName' : commandName },
            'addOnCommandParameters' : {}
        }
    }
    return json.dumps (requestData).encode ('utf-8')


def RunTapirCommand (archicadPort, commandName, timeoutSeconds = None):
    # The opener ignores the proxy settings: a system proxy could otherwise
    # intercept the requests to 127.0.0.1.
    if timeoutSeconds is None:
        timeoutSeconds = ARCHICAD_COMMAND_TIMEOUT_SECONDS
    request = urllib.request.Request ('http://127.0.0.1:{0}'.format (archicadPort), data = GetTapirCommandRequestData (commandName),
        headers = { 'Content-Type' : 'application/json' })
    opener = urllib.request.build_opener (urllib.request.ProxyHandler ({}))
    with opener.open (request, timeout = timeoutSeconds) as response:
        responseJson = json.loads (response.read ().decode ('utf-8'))
    try:
        return responseJson['result']['addOnCommandResponse']
    except (KeyError, TypeError):
        raise InstallerError (GetText ('archicadCommandFailed', commandName, responseJson))


def GetArchicadLocation (archicadPort):
    try:
        return RunTapirCommand (archicadPort, 'GetArchicadLocation')['archicadLocation']
    except Exception as e:
        raise InstallerError (GetText ('archicadConnectionFailed', archicadPort, e))


def AllowArchicadToComeToFront (archicadPid):
    # Windows only lets the foreground process, the installer, pass the
    # foreground on: otherwise Archicad's save dialog may stay behind the
    # installer window, flashing in the taskbar only.
    if not IsUsingWindows () or archicadPid is None:
        return
    try:
        import ctypes
        import ctypes.wintypes
        user32 = ctypes.WinDLL ('user32', use_last_error = True)
        user32.AllowSetForegroundWindow.argtypes = [ctypes.wintypes.DWORD]
        user32.AllowSetForegroundWindow.restype = ctypes.wintypes.BOOL
        user32.AllowSetForegroundWindow (archicadPid)
    except Exception:
        pass


def QuitArchicad (archicadPort):
    # Archicad may answer only once the user answered its save prompt. A
    # refusal then still fails the update at once.
    try:
        response = RunTapirCommand (archicadPort, 'QuitArchicad', ARCHICAD_QUIT_TIMEOUT_SECONDS)
    except InstallerError as e:
        # Archicad answered without running the command.
        raise InstallerError (GetText ('archicadDidNotQuit', e))
    except Exception:
        # The connection may drop while Archicad is quitting. Whether it
        # quit is checked afterwards.
        return
    if isinstance (response, dict) and response.get ('success') is False:
        # Archicad refuses to quit, for example while another add-on works.
        # Waiting for it would not change that.
        error = response.get ('error')
        reason = error.get ('message') if isinstance (error, dict) else None
        raise InstallerError (GetText ('archicadDidNotQuit', reason or GetText ('quittingRefused')))


class QuitArchicadRequest (threading.Thread):
    # Sends QuitArchicad in the background, so that the wait for its answer
    # can show what it waits for and react to Cancel.
    def __init__ (self, archicadPort):
        threading.Thread.__init__ (self, daemon = True)
        self.archicadPort = archicadPort
        self.error = None

    def run (self):
        try:
            QuitArchicad (self.archicadPort)
        except InstallerError as e:
            self.error = e


def IsArchicadAnswering (archicadPort):
    # Connecting gets the full timeout: Windows refuses a closed port only
    # after retries, which take about 2 s. A connection means that Archicad
    # still runs, so its answer is not waited for long: Archicad gives none
    # while busy, for example with its save prompt. A timeout of either
    # means that Archicad still runs. http.client ignores the proxy settings.
    connection = http.client.HTTPConnection ('127.0.0.1', archicadPort, timeout = ARCHICAD_COMMAND_TIMEOUT_SECONDS)
    try:
        connection.connect ()
        connection.sock.settimeout (ARCHICAD_ANSWER_TIMEOUT_SECONDS)
        connection.request ('POST', '/', GetTapirCommandRequestData ('GetAddOnVersion'),
            { 'Content-Type' : 'application/json', 'Connection' : 'close' })
        connection.getresponse ().read ()
    except socket.timeout:
        return True
    except (OSError, http.client.HTTPException):
        # The port is closed, or Archicad dropped the connection as it quits.
        return False
    finally:
        connection.close ()
    return True


def WaitForProcessToExit (pid, timeoutSeconds):
    # Returns False if the process still runs after the timeout.
    if IsUsingWindows ():
        # os.kill (pid, 0) would terminate the process on Windows.
        import ctypes
        import ctypes.wintypes
        SYNCHRONIZE = 0x00100000
        WAIT_TIMEOUT = 0x00000102
        kernel32 = ctypes.WinDLL ('kernel32', use_last_error = True)
        kernel32.OpenProcess.argtypes = [ctypes.wintypes.DWORD, ctypes.wintypes.BOOL, ctypes.wintypes.DWORD]
        kernel32.OpenProcess.restype = ctypes.wintypes.HANDLE
        kernel32.WaitForSingleObject.argtypes = [ctypes.wintypes.HANDLE, ctypes.wintypes.DWORD]
        kernel32.WaitForSingleObject.restype = ctypes.wintypes.DWORD
        kernel32.CloseHandle.argtypes = [ctypes.wintypes.HANDLE]
        processHandle = kernel32.OpenProcess (SYNCHRONIZE, False, pid)
        if not processHandle:
            # The process is gone (or not accessible; then the replace
            # retries wait for the add-on file lock instead).
            return True
        try:
            return kernel32.WaitForSingleObject (processHandle, int (timeoutSeconds * 1000)) != WAIT_TIMEOUT
        finally:
            kernel32.CloseHandle (processHandle)
    deadline = time.monotonic () + timeoutSeconds
    while True:
        try:
            os.kill (pid, 0)
        except ProcessLookupError:
            return True
        except PermissionError:
            # The process exists, it only belongs to another user.
            pass
        if time.monotonic () >= deadline:
            return False
        time.sleep (ARCHICAD_POLL_INTERVAL_SECONDS)


def QuitArchicadAndWait (updateTarget, cancelEvent = None, waitingCallback = None, setWaitingForQuit = None):
    # Raises only while Archicad still runs: then nothing may be replaced
    # and it must not be started a second time. The user may answer
    # Archicad's save prompt any time later, so with a cancel event (the
    # GUI) there is no deadline. Without one (console mode, for automated
    # runs) there is, so that it never hangs. waitingCallback (True) tells
    # that Archicad takes long to quit, (False) that the wait ended.
    # setWaitingForQuit (from UpdateLock) tells other updates that this one
    # waits for Archicad to quit, from just before Archicad is asked to quit
    # until the wait ended, however it ended: only meanwhile may they tell
    # the user to quit Archicad.
    startTime = time.monotonic ()
    quitRequest = QuitArchicadRequest (updateTarget.archicadPort)
    isWaitingReported = False
    if setWaitingForQuit is not None:
        setWaitingForQuit (True)
    try:
        quitRequest.start ()
        while True:
            # While the quit request gets no answer, Archicad still runs:
            # quitting would drop the connection.
            if not quitRequest.is_alive ():
                if quitRequest.error is not None:
                    raise quitRequest.error
                if not IsArchicadAnswering (updateTarget.archicadPort):
                    break
            # Only reported once Archicad was found running, as it may have
            # quit while the previous check or wait took long.
            if waitingCallback is not None and not isWaitingReported and time.monotonic () - startTime >= ARCHICAD_QUIT_NOTICE_SECONDS:
                isWaitingReported = True
                waitingCallback (True)
            if cancelEvent is not None:
                if cancelEvent.is_set ():
                    raise UpdateCancelledError (GetText ('updateCancelled'))
            elif time.monotonic () - startTime >= ARCHICAD_QUIT_TIMEOUT_SECONDS:
                raise InstallerError (GetText ('archicadDidNotQuit', GetText ('quittingCancelled')))
            if quitRequest.is_alive ():
                # Wakes up at once on the answer.
                quitRequest.join (ARCHICAD_POLL_INTERVAL_SECONDS)
            elif cancelEvent is not None:
                # Wakes up at once on cancel, and checks the port first.
                cancelEvent.wait (ARCHICAD_POLL_INTERVAL_SECONDS)
            else:
                time.sleep (ARCHICAD_POLL_INTERVAL_SECONDS)
    finally:
        if setWaitingForQuit is not None:
            setWaitingForQuit (False)
        if isWaitingReported:
            waitingCallback (False)
    # Once the port closed, Archicad has quit: from here on it is started
    # again whatever happens, also when the wait was cancelled meanwhile, and
    # the update cannot be repeated with this target.
    updateTarget.archicadWasQuit = True
    if updateTarget.archicadPid is None:
        return
    # The port closes before the process ends. On Windows the process keeps
    # the add-on file locked, and on macOS the new Archicad would start
    # while the old one still exits. The process may also stay much longer,
    # for example behind a crash report dialog: then the update goes on
    # anyway (the Windows replace retries wait for the file lock), as
    # Archicad would otherwise not be started again.
    try:
        WaitForProcessToExit (updateTarget.archicadPid, ARCHICAD_PROCESS_EXIT_TIMEOUT_SECONDS)
    except Exception:
        pass


def GetArchicadEnvironment ():
    # The frozen installer sets variables for its own Python: PyInstaller's
    # tkinter hook points TCL_LIBRARY and TK_LIBRARY at the installer's Tcl/Tk
    # and the bootloader sets _PYI_* (_MEIPASS2 in older versions). Archicad
    # started with them passes them on to the scripts it runs, whose Python
    # then loads the installer's Tcl/Tk files and fails to open a window.
    environment = dict (os.environ)
    if getattr (sys, 'frozen', False):
        for name in list (environment):
            if name in ('TCL_LIBRARY', 'TK_LIBRARY', '_MEIPASS2') or name.startswith ('_PYI_'):
                del environment[name]
    return environment


def StartArchicad (archicadLocation):
    environment = GetArchicadEnvironment ()
    if IsUsingMacOS ():
        # Archicad is only started once its port closed, so an instance that
        # is still there is exiting: plain open would only activate that one.
        # open passes its environment on to Archicad.
        subprocess.Popen (['open', '-n', archicadLocation], env = environment)
    elif IsUsingWindows ():
        # The installer may run as administrator (the Add-On starts it with
        # the administrator prompt), so Archicad started directly would too.
        # Explorer starts it as the logged in user.
        subprocess.Popen ([os.path.join (os.environ.get ('SystemRoot', 'C:\\Windows'), 'explorer.exe'), archicadLocation], env = environment)
    else:
        subprocess.Popen ([archicadLocation], env = environment)


def RemovePathQuietly (path):
    try:
        RemovePath (path)
    except OSError:
        pass


def GetNewAddOnPath (targetPath):
    # The new copy is created next to the target, on the same volume, so
    # that it can be renamed into place.
    return targetPath + '.new'


def GetOldAddOnPath (targetPath):
    # Where the old macOS bundle is moved aside until the new one is in place.
    return targetPath + '.old'


def RemoveNewAddOnCopy (targetPath):
    # Only while the add-on is in place: if a failed replace left it missing,
    # the copies next to it are the only ones left.
    if os.path.lexists (targetPath):
        RemovePathQuietly (GetNewAddOnPath (targetPath))


def PrepareAddOnUpdate (downloadedFilePath, targetPath, workFolderPath):
    # Does what can fail without touching the installed add-on, so that a
    # failure leaves Archicad running. Returns the path to move into place.
    if IsUsingMacOS ():
        extractFolderPath = os.path.join (workFolderPath, 'Extracted')
        os.makedirs (extractFolderPath)
        result = subprocess.run (['ditto', '-x', '-k', downloadedFilePath, extractFolderPath], capture_output = True, text = True)
        if result.returncode != 0:
            raise InstallerError (GetText ('extractFailed', os.path.basename (downloadedFilePath), result.stderr.strip ()))
        bundleNames = [entryName for entryName in os.listdir (extractFolderPath) if entryName.lower ().endswith ('.bundle')]
        if len (bundleNames) != 1:
            raise InstallerError (GetText ('notOneBundle', os.path.basename (downloadedFilePath)))
        return os.path.join (extractFolderPath, bundleNames[0])
    # Copying next to the add-on also checks that its folder is writable.
    newFilePath = GetNewAddOnPath (targetPath)
    try:
        RemovePath (newFilePath)
        shutil.copyfile (downloadedFilePath, newFilePath)
    except PermissionError:
        raise InstallerError (GetText ('permissionDenied'))
    except OSError as e:
        raise InstallerError (GetText ('copyNextToFailed', targetPath, e))
    return newFilePath


def ReplaceAddOnMac (extractedBundlePath, targetPath):
    # The bundle is replaced, not merged, so files removed from the add-on
    # do not stay. The new bundle gets the name of the target, which
    # Archicad's add-on list refers to; the asset's bundle name may differ.
    # The old bundle is moved aside and only deleted once the new one is in
    # place, so it is never half deleted, and a failure puts it back. Returns
    # a warning text when the old bundle could not be deleted.
    newBundlePath = GetNewAddOnPath (targetPath)
    oldBundlePath = GetOldAddOnPath (targetPath)
    quotedNewPath = shlex.quote (newBundlePath)
    quotedOldPath = shlex.quote (oldBundlePath)
    quotedTargetPath = shlex.quote (targetPath)
    oldBundleNotDeletedText = GetText ('oldBundleNotDeleted', oldBundlePath)
    # Leftovers of an earlier attempt are only deleted while the target is
    # there, so that they are never the only copy.
    if not os.path.isdir (targetPath):
        raise InstallerError (GetText ('addOnToUpdateNotFound', targetPath))
    try:
        RemovePath (newBundlePath)
        RemovePath (oldBundlePath)
        subprocess.run (['ditto', extractedBundlePath, newBundlePath], check = True, capture_output = True)
        os.rename (targetPath, oldBundlePath)
        try:
            os.rename (newBundlePath, targetPath)
        except OSError as e:
            try:
                os.rename (oldBundlePath, targetPath)
            except OSError:
                # Not a PermissionError, so that the fallback below does not
                # run: it expects the target in place.
                raise InstallerError (GetText ('replaceAndMoveBackFailed', targetPath, e, oldBundlePath))
            raise
    except (PermissionError, subprocess.CalledProcessError):
        # The same steps. If the new bundle cannot be moved into place, the
        # old one is moved back and the command fails. Once it is in place,
        # an old bundle that cannot be deleted (even root cannot delete a
        # locked file) is only a warning, as below.
        RunShellCommandWithAdminPrivilegesMac (' && '.join ([
            'rm -rf {0}'.format (quotedNewPath),
            'rm -rf {0}'.format (quotedOldPath),
            'ditto {0} {1}'.format (shlex.quote (extractedBundlePath), quotedNewPath),
            'mv {0} {1}'.format (quotedTargetPath, quotedOldPath),
            '{{ mv {0} {1} || {{ mv {2} {1}; false; }}; }}'.format (quotedNewPath, quotedTargetPath, quotedOldPath),
            '{{ rm -rf {0} || true; }}'.format (quotedOldPath),
        ]))
        return oldBundleNotDeletedText if os.path.lexists (oldBundlePath) else None
    try:
        RemovePath (oldBundlePath)
    except PermissionError:
        # Some files of the old bundle may belong to another user, although
        # its folder is writable.
        try:
            RunShellCommandWithAdminPrivilegesMac ('rm -rf {0}'.format (quotedOldPath))
        except InstallerError:
            return oldBundleNotDeletedText
    except OSError:
        return oldBundleNotDeletedText
    return None


def ReplaceAddOnWin (newFilePath, targetPath, retryTimeoutSeconds = None):
    # Archicad releases the lock on the loaded add-on only once its process
    # has fully exited, which can be well after its port closed. The waiting
    # mode passes 0: the process has exited already, so a locked file means
    # another Archicad runs, and the replacement is given up at once.
    if retryTimeoutSeconds is None:
        retryTimeoutSeconds = REPLACE_RETRY_TIMEOUT_SECONDS
    deadline = time.monotonic () + retryTimeoutSeconds
    while True:
        try:
            os.replace (newFilePath, targetPath)
            return
        except OSError as e:
            if time.monotonic () >= deadline:
                if isinstance (e, PermissionError):
                    raise InstallerError (GetText ('permissionDenied'))
                raise InstallerError (GetText ('replaceFailed', targetPath, e))
            time.sleep (1.0)


def ReplaceAddOn (preparedPath, targetPath, retryTimeoutSeconds = None):
    # Returns a warning text, or None.
    if IsUsingMacOS ():
        return ReplaceAddOnMac (preparedPath, targetPath)
    ReplaceAddOnWin (preparedPath, targetPath, retryTimeoutSeconds)
    return None


# The pending marker of the waiting mode (TapirPendingUpdate_<hash>.txt in
# the temporary folder, written by the Add-On): five lines (the version, the
# installer path, the add-on path, the Archicad process id, the Add-On
# version that arranged the update), then 'key=value' lines that the Add-On
# and this installer append. The Add-On treats the marker as stale when the
# installer process it names is gone, so a killed installer leaves no update
# pending (#2182), and process ids are compared with their start times, as
# an id is reused once its process has exited.
MARKER_FIXED_LINE_COUNT = 5
MARKER_ARCHICAD_START_KEY = 'archicadStart'   # the start time of the Archicad to wait for (Add-On)
MARKER_INSTALLER_PID_KEY = 'installerPid'     # the process that waits (this installer)
MARKER_INSTALLER_START_KEY = 'installerStart'
MARKER_ALSO_WAIT_FOR_KEY = 'alsoWaitFor'      # '<pid> <start time>' of another Archicad on the same add-on (Add-On)
# Start times are whole seconds since 1970; the Add-On computes the same value.
PROCESS_START_TIME_TOLERANCE_SECONDS = 1


def GetProcessStartTime (pid):
    # The start time of a process in whole seconds since 1970, or None when
    # it is not running or the time cannot be read (then only the process id
    # is compared). The Add-On computes the same value (TapirPalette.cpp).
    try:
        if IsUsingWindows ():
            import ctypes
            import ctypes.wintypes
            PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
            kernel32 = ctypes.WinDLL ('kernel32', use_last_error = True)
            kernel32.OpenProcess.argtypes = [ctypes.wintypes.DWORD, ctypes.wintypes.BOOL, ctypes.wintypes.DWORD]
            kernel32.OpenProcess.restype = ctypes.wintypes.HANDLE
            kernel32.CloseHandle.argtypes = [ctypes.wintypes.HANDLE]
            fileTimes = [ctypes.wintypes.FILETIME () for _ in range (4)]
            kernel32.GetProcessTimes.argtypes = [ctypes.wintypes.HANDLE] + [ctypes.POINTER (ctypes.wintypes.FILETIME)] * 4
            kernel32.GetProcessTimes.restype = ctypes.wintypes.BOOL
            processHandle = kernel32.OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, False, pid)
            if not processHandle:
                return None
            try:
                if not kernel32.GetProcessTimes (processHandle, *[ctypes.byref (fileTime) for fileTime in fileTimes]):
                    return None
            finally:
                kernel32.CloseHandle (processHandle)
            creationTime = (fileTimes[0].dwHighDateTime << 32) | fileTimes[0].dwLowDateTime
            # 100 ns steps since 1601
            return (creationTime - 116444736000000000) // 10000000
        if IsUsingMacOS ():
            import ctypes
            import ctypes.util
            # struct proc_bsdinfo of <sys/proc_info.h>: pbi_pid is the 32-bit
            # field at offset 12, pbi_start_tvsec the 64-bit field at offset
            # 120 of the 136 bytes. The pid is checked, so that a different
            # layout gives no start time rather than a wrong one.
            PROC_PIDTBSDINFO = 3
            PROC_BSDINFO_SIZE = 136
            PBI_PID_OFFSET = 12
            PBI_START_TVSEC_OFFSET = 120
            libproc = ctypes.CDLL (ctypes.util.find_library ('proc') or '/usr/lib/libproc.dylib', use_errno = True)
            libproc.proc_pidinfo.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_int]
            libproc.proc_pidinfo.restype = ctypes.c_int
            buffer = ctypes.create_string_buffer (PROC_BSDINFO_SIZE)
            if libproc.proc_pidinfo (pid, PROC_PIDTBSDINFO, 0, buffer, PROC_BSDINFO_SIZE) != PROC_BSDINFO_SIZE:
                return None
            if int.from_bytes (buffer.raw[PBI_PID_OFFSET : PBI_PID_OFFSET + 4], sys.byteorder) != pid:
                return None
            return int.from_bytes (buffer.raw[PBI_START_TVSEC_OFFSET : PBI_START_TVSEC_OFFSET + 8], sys.byteorder)
        # Linux (the tests): field 22 of /proc/<pid>/stat is the start in
        # clock ticks since the boot, whose time /proc/stat gives.
        with open ('/proc/{0}/stat'.format (pid)) as statFile:
            startTicks = int (statFile.read ().rsplit (')', 1)[1].split ()[19])
        with open ('/proc/stat') as systemStatFile:
            bootTime = next (int (line.split ()[1]) for line in systemStatFile if line.startswith ('btime '))
        return bootTime + startTicks // os.sysconf ('SC_CLK_TCK')
    except Exception:
        return None


def IsSameProcessStart (pid, expectedStartTime):
    # False when the process id now belongs to a process that started later:
    # the expected process has exited and its id was reused. A process that
    # reuses an id always starts after the one that had it, so an earlier or
    # unreadable start time counts as the same process: a wrong reading can
    # only make the installer wait longer, never replace the add-on of an
    # Archicad that still runs.
    if expectedStartTime is None:
        return True
    startTime = GetProcessStartTime (pid)
    return startTime is None or startTime <= expectedStartTime + PROCESS_START_TIME_TOLERANCE_SECONDS


def ReadPendingMarkerEntries (markerPath):
    # The 'key=value' lines after the fixed lines, as (key, value) pairs; an
    # empty list when the marker cannot be read.
    try:
        with open (markerPath, encoding = 'utf-8') as markerFile:
            lines = markerFile.read ().split ('\n')
    except (OSError, UnicodeDecodeError):
        return []
    entries = []
    for line in lines[MARKER_FIXED_LINE_COUNT:]:
        key, separator, value = line.partition ('=')
        if separator:
            entries.append ((key.strip (), value.strip ()))
    return entries


def ParseProcessEntry (value):
    # '<pid> <start time>' (the start time may be missing) -> (pid, start time or None), or None.
    parts = value.split ()
    try:
        pid = int (parts[0])
        startTime = int (parts[1]) if len (parts) > 1 else None
    except (IndexError, ValueError):
        return None
    # A start time the Add-On could not read is not one (it may write -1).
    if startTime is not None and startTime <= 0:
        startTime = None
    return (pid, startTime) if pid > 0 else None


def GetMarkerInteger (entries, key):
    for entryKey, value in entries:
        if entryKey == key:
            try:
                number = int (value)
            except ValueError:
                return None
            # A value the Add-On could not read is not one (it may write -1).
            return number if number > 0 else None
    return None


def AppendToPendingMarker (markerPath, entries):
    # Appends 'key=value' lines, only to a marker that is there: one the
    # Add-On deleted as stale is not written again.
    if markerPath is None or not os.path.isfile (markerPath):
        return False
    try:
        with open (markerPath, 'r+', encoding = 'utf-8') as markerFile:
            content = markerFile.read ()
            if content and not content.endswith ('\n'):
                markerFile.write ('\n')
            markerFile.write (''.join ('{0}={1}\n'.format (key, value) for key, value in entries))
        return True
    except OSError:
        return False


def IsCalledOff (updateTarget):
    # An automatic update is called off by deleting its marker: the Add-On does
    # that when the user turns Update Tapir Automatically off in the Tapir menu
    # or chooses another update channel while the installer waits. The update it
    # arranges next has a marker of the same name, with its own installer in it.
    return (IS_AUTOMATIC and updateTarget.waitForArchicadExit and updateTarget.pendingMarkerPath is not None
        and (not os.path.isfile (updateTarget.pendingMarkerPath) or IsMarkerOfAnotherInstaller (updateTarget)))


def IsMarkerOfAnotherInstaller (updateTarget):
    try:
        with open (updateTarget.pendingMarkerPath, 'r', encoding = 'utf-8') as markerFile:
            entries = [line.rstrip ('\n').partition ('=') for line in markerFile]
    except (OSError, ValueError):
        return False
    pids = [value for key, _, value in entries if key == MARKER_INSTALLER_PID_KEY]
    return len (pids) > 0 and str (os.getpid ()) not in pids


def RegisterWaitingInstaller (updateTarget):
    # Tells the Add-On which process waits, so that it can tell a pending
    # update from one whose installer was killed or crashed.
    pid = os.getpid ()
    startTime = GetProcessStartTime (pid)
    entries = [(MARKER_INSTALLER_PID_KEY, pid)]
    if startTime is not None:
        entries.append ((MARKER_INSTALLER_START_KEY, startTime))
    AppendToPendingMarker (updateTarget.pendingMarkerPath, entries)


def WaitForProcessIdentityToExit (pid, startTime, cancelEvent = None):
    # Returns once the process has exited, at once when the id belongs to a
    # process that started at another time (the expected one exited and its
    # id was reused). On Windows the process handle is opened once and held,
    # so the id cannot be reused while it is waited for. Raises
    # UpdateCancelledError when cancelEvent is set.
    def CheckCancelled ():
        if cancelEvent is not None and cancelEvent.is_set ():
            raise UpdateCancelledError (GetText ('waitingCancelled'))

    if not IsSameProcessStart (pid, startTime):
        return
    if IsUsingWindows ():
        import ctypes
        import ctypes.wintypes
        SYNCHRONIZE = 0x00100000
        WAIT_TIMEOUT = 0x00000102
        kernel32 = ctypes.WinDLL ('kernel32', use_last_error = True)
        kernel32.OpenProcess.argtypes = [ctypes.wintypes.DWORD, ctypes.wintypes.BOOL, ctypes.wintypes.DWORD]
        kernel32.OpenProcess.restype = ctypes.wintypes.HANDLE
        kernel32.WaitForSingleObject.argtypes = [ctypes.wintypes.HANDLE, ctypes.wintypes.DWORD]
        kernel32.WaitForSingleObject.restype = ctypes.wintypes.DWORD
        kernel32.CloseHandle.argtypes = [ctypes.wintypes.HANDLE]
        processHandle = kernel32.OpenProcess (SYNCHRONIZE, False, pid)
        if not processHandle:
            # Gone, or not accessible: the replace then finds the add-on
            # file locked if it still runs.
            return
        try:
            while kernel32.WaitForSingleObject (processHandle, int (ARCHICAD_POLL_INTERVAL_SECONDS * 1000)) == WAIT_TIMEOUT:
                CheckCancelled ()
        finally:
            kernel32.CloseHandle (processHandle)
        return
    while not WaitForProcessToExit (pid, ARCHICAD_POLL_INTERVAL_SECONDS):
        CheckCancelled ()
        if not IsSameProcessStart (pid, startTime):
            return


def WaitForArchicadExit (updateTarget, cancelEvent = None, reportStatus = None):
    # Waiting mode: returns once the Archicad process has exited (at once if
    # it is gone already), however it exited, and then every other Archicad
    # that runs the same add-on file and added itself to the pending marker
    # (alsoWaitFor), also one started while this one waited. Waits without a
    # deadline, as Archicad may run for days; raises UpdateCancelledError
    # when cancelEvent is set (the GUI's Cancel button).
    entries = ReadPendingMarkerEntries (updateTarget.pendingMarkerPath) if updateTarget.pendingMarkerPath else []
    WaitForProcessIdentityToExit (updateTarget.archicadPid, GetMarkerInteger (entries, MARKER_ARCHICAD_START_KEY), cancelEvent)
    waitedProcesses = { updateTarget.archicadPid }
    while updateTarget.pendingMarkerPath is not None:
        otherProcesses = []
        for key, value in ReadPendingMarkerEntries (updateTarget.pendingMarkerPath):
            process = ParseProcessEntry (value) if key == MARKER_ALSO_WAIT_FOR_KEY else None
            if process is not None and process[0] not in waitedProcesses:
                otherProcesses.append (process)
        if len (otherProcesses) == 0:
            return
        if reportStatus is not None:
            reportStatus (GetText ('statusWaitingForOtherArchicad'))
        for pid, startTime in otherProcesses:
            WaitForProcessIdentityToExit (pid, startTime, cancelEvent)
            waitedProcesses.add (pid)


def GetProgramName (processPath):
    # The lowercase file name of a program path, with either separator.
    return re.split (r'[\\/]', processPath)[-1].lower ()


def IsArchicadVersionRunning (version):
    # Whether an Archicad of this version runs (by its program, on Windows and
    # macOS): one whose version cannot be told from its path counts too. The
    # process ids in the marker cover the Archicads that registered; this also
    # finds one that never did, e.g. started before the update was arranged
    # with its palette closed, or reopened at login by the system. On Windows
    # the processes of other users or of an elevated Archicad may be missed;
    # there the add-on file stays locked while it runs.
    try:
        if IsUsingWindows ():
            processPaths = [path for path in GetRunningProcessPathsWin () if GetProgramName (path) == 'archicad.exe']
        elif IsUsingMacOS ():
            processPaths = [path for path in GetRunningProcessPathsMac ()
                if '.app/contents/macos/' in path.lower () and GetProgramName (path) == 'archicad']
        else:
            return False
    except Exception:
        return False
    for processPath in processPaths:
        processVersion = GetArchicadVersionFromName (processPath)
        if processVersion is None or str (processVersion) == str (version):
            return True
    return False


def WaitWhileArchicadVersionRuns (updateTarget, cancelEvent = None, reportStatus = None):
    # The last guard before the add-on is replaced: an Archicad of its
    # version that still runs is waited for, so the add-on is never replaced
    # under it.
    isReported = False
    while IsArchicadVersionRunning (updateTarget.version):
        if not isReported and reportStatus is not None:
            reportStatus (GetText ('statusWaitingForOtherArchicad'))
            isReported = True
        deadline = time.monotonic () + ARCHICAD_RUNNING_POLL_SECONDS
        while time.monotonic () < deadline:
            if cancelEvent is not None and cancelEvent.is_set ():
                raise UpdateCancelledError (GetText ('waitingCancelled'))
            time.sleep (ARCHICAD_POLL_INTERVAL_SECONDS)


def RemovePendingMarker (updateTarget):
    # Not the marker of the update that replaced a called off one.
    if updateTarget.pendingMarkerPath is not None and not IsMarkerOfAnotherInstaller (updateTarget):
        RemovePathQuietly (updateTarget.pendingMarkerPath)


# Finishing the update at the next login. Most people close Archicad by
# shutting the computer down or logging off, which ends this waiting
# installer too, before or while Archicad exits. So that the update is not
# lost then, the waiting installer asks the system to run it again at the
# next login with --finishUpdate: on Windows through a RunOnce value of the
# user (registered when the wait starts, as a process that is ended gets no
# warning, and removed when the wait ends), on macOS through a LaunchAgent,
# registered when the system asks the installer to quit while it waits (a
# logout), which removes itself when it runs. --finishUpdate reads the add-on
# and version from a small file next to the pending marker, deletes it, and
# runs update mode without an Archicad to quit.
FINISH_UPDATE_RUN_ONCE_KEY = r'Software\Microsoft\Windows\CurrentVersion\RunOnce'
FINISH_UPDATE_LAUNCH_AGENT_PREFIX = 'com.enzyme-apd.tapir.'
FINISH_UPDATE_RUN_ONCE_MAX_LENGTH = 260


def GetFinishUpdateName (updateTarget):
    # 'TapirFinishUpdate_<hash>' from the marker 'TapirPendingUpdate_<hash>.txt',
    # so that each add-on file has its own; None without a marker.
    if updateTarget.pendingMarkerPath is None:
        return None
    markerName = os.path.splitext (os.path.basename (updateTarget.pendingMarkerPath))[0]
    return 'TapirFinishUpdate_' + markerName.rsplit ('_', 1)[-1]


def GetFinishUpdateRequestPath (updateTarget):
    name = GetFinishUpdateName (updateTarget)
    if name is None:
        return None
    return os.path.join (os.path.dirname (os.path.abspath (updateTarget.pendingMarkerPath)), name + '.json')


def WriteFinishUpdateRequest (updateTarget):
    # Returns the path of the request file, or None.
    requestPath = GetFinishUpdateRequestPath (updateTarget)
    if requestPath is None:
        return None
    request = { 'addOnFile' : updateTarget.addOnFilePath, 'version' : updateTarget.version }
    if updateTarget.includeBetas:
        request['includeBetas'] = True
    if IS_AUTOMATIC:
        request['automatic'] = True
    with open (requestPath, 'w', encoding = 'utf-8') as requestFile:
        json.dump (request, requestFile)
    return requestPath


def ReadFinishUpdateRequest (requestPath):
    # The request of --finishUpdate, deleted once read, or None when it is
    # not there (the update was finished or given up already).
    try:
        with open (requestPath, encoding = 'utf-8') as requestFile:
            request = json.load (requestFile)
    except (OSError, ValueError):
        return None
    RemovePathQuietly (requestPath)
    if not isinstance (request, dict) or not isinstance (request.get ('addOnFile'), str) or not request.get ('version'):
        return None
    return request


def GetFinishUpdateArguments (request, language = None):
    # The update mode options that finish the update of a request.
    versionsOption = '--betaVersions' if request.get ('includeBetas') else '--versions'
    arguments = ['--addOnFile', request['addOnFile'], versionsOption, str (request['version'])]
    if request.get ('automatic') is True:
        arguments.append ('--automatic')
    if language is not None:
        arguments += ['--language', language]
    return arguments


def GetFinishUpdateCommandLine (requestPath):
    program, programArguments = GetOwnCommandLine (['--finishUpdate', requestPath])
    return subprocess.list2cmdline ([program] + programArguments)


def RegisterFinishAtNextLoginWin (updateTarget):
    # Returns True when registered.
    if not IsUsingWindows ():
        return False
    try:
        import winreg
        requestPath = WriteFinishUpdateRequest (updateTarget)
        if requestPath is None:
            return False
        commandLine = GetFinishUpdateCommandLine (requestPath)
        if len (commandLine) >= FINISH_UPDATE_RUN_ONCE_MAX_LENGTH:
            # Windows does not run a longer RunOnce command.
            RemovePathQuietly (requestPath)
            return False
        with winreg.CreateKey (winreg.HKEY_CURRENT_USER, FINISH_UPDATE_RUN_ONCE_KEY) as key:
            winreg.SetValueEx (key, GetFinishUpdateName (updateTarget), 0, winreg.REG_SZ, commandLine)
        return True
    except Exception:
        return False


def UnregisterFinishAtNextLogin (updateTarget):
    # The wait ended here (updated, given up or cancelled): nothing is left
    # to finish at the next login.
    requestPath = GetFinishUpdateRequestPath (updateTarget)
    if requestPath is not None:
        RemovePathQuietly (requestPath)
    if IsUsingWindows () and GetFinishUpdateName (updateTarget) is not None:
        try:
            import winreg
            with winreg.OpenKey (winreg.HKEY_CURRENT_USER, FINISH_UPDATE_RUN_ONCE_KEY, 0, winreg.KEY_SET_VALUE) as key:
                winreg.DeleteValue (key, GetFinishUpdateName (updateTarget))
        except OSError:
            pass


def GetFinishUpdateLaunchAgentPath (updateTarget, launchAgentsFolderPath = None):
    if launchAgentsFolderPath is None:
        launchAgentsFolderPath = os.path.join (os.path.expanduser ('~'), 'Library', 'LaunchAgents')
    return os.path.join (launchAgentsFolderPath, FINISH_UPDATE_LAUNCH_AGENT_PREFIX + GetFinishUpdateName (updateTarget) + '.plist')


def GetFinishUpdateLaunchAgent (updateTarget, requestPath, plistPath):
    # Runs the installer once at the next login. It deletes its own plist
    # first, so that it never runs a second time, also when the installer is
    # gone by then.
    program, programArguments = GetOwnCommandLine (['--finishUpdate', requestPath])
    return {
        'Label' : os.path.splitext (os.path.basename (plistPath))[0],
        'ProgramArguments' : ['/bin/sh', '-c', 'rm -f ' + shlex.quote (plistPath) + '; exec "$@"', 'sh', program] + programArguments,
        'RunAtLoad' : True,
    }


def RegisterFinishAtNextLoginMac (updateTarget, launchAgentsFolderPath = None):
    # Returns True when registered.
    if GetFinishUpdateName (updateTarget) is None or IsCalledOff (updateTarget):
        return False
    try:
        requestPath = WriteFinishUpdateRequest (updateTarget)
        plistPath = GetFinishUpdateLaunchAgentPath (updateTarget, launchAgentsFolderPath)
        os.makedirs (os.path.dirname (plistPath), exist_ok = True)
        with open (plistPath, 'wb') as plistFile:
            plistlib.dump (GetFinishUpdateLaunchAgent (updateTarget, requestPath, plistPath), plistFile)
        return True
    except Exception:
        return False


def GetReleaseName (releaseInfo):
    tagName = releaseInfo.get ('tag_name', '?')
    # The fallback release info has no real tag.
    return GetText ('latestVersion') if tagName == 'latest' else tagName


def UpdateAddOn (updateTarget, releaseInfo, dryRun, statusCallback = None, progressCallback = None, cancelEvent = None, waitingCallback = None,
        setWaitingForQuit = None):
    """Replaces the add-on of update mode with the latest release, quitting
    Archicad before and starting it again after. Returns a human readable
    result string, or raises InstallerError (UpdateCancelledError when the
    wait for Archicad to quit was cancelled through cancelEvent), or
    InstallerWarning when Tapir was updated, but something is left to do by
    hand. cancelEvent, waitingCallback and setWaitingForQuit (the function
    that UpdateLock yields): see QuitArchicadAndWait."""
    def ReportStatus (statusText):
        if statusCallback is not None:
            statusCallback (statusText)

    def OnWaitingForArchicad (isWaiting):
        if isWaiting:
            ReportStatus (GetText ('statusWaitingForArchicad'))
        if waitingCallback is not None:
            waitingCallback (isWaiting)

    targetPath = updateTarget.addOnFilePath
    archicadPort = updateTarget.archicadPort
    isWaitingMode = updateTarget.waitForArchicadExit
    restartArchicad = archicadPort is not None and updateTarget.restartArchicad and not isWaitingMode
    # However a waiting update ends, nothing is pending any more afterwards;
    # a dry run touches nothing, so it leaves the marker alone.
    removesPendingMarker = isWaitingMode and not dryRun
    workFolderPath = tempfile.mkdtemp (prefix = 'TapirInstaller_')
    try:
        if removesPendingMarker:
            RegisterWaitingInstaller (updateTarget)
            if updateTarget.administratorDeclined:
                # Waiting days for Archicad would end in a replace that fails.
                raise InstallerError (GetText ('waitingNeedsAdministrator'))
        asset = FindAssetForVersion (releaseInfo, updateTarget.version)
        if asset is None:
            raise InstallerError (GetText ('noAddOnForVersion', updateTarget.version, releaseInfo.get ('tag_name', '?')))
        # Archicad is only quit once the download succeeded.
        try:
            downloadedFilePath = DownloadAsset (asset, workFolderPath, progressCallback)
        except InstallerError:
            raise
        except Exception as e:
            raise InstallerError (GetText ('downloadFailed', asset['name'], e))
        if isWaitingMode:
            if dryRun:
                return GetText ('dryRunWaiting', updateTarget.archicadPid, targetPath, asset['name'])
            return UpdateAddOnWhenArchicadExits (updateTarget, releaseInfo, downloadedFilePath, workFolderPath, ReportStatus, cancelEvent,
                OnWaitingForArchicad)
        if dryRun:
            steps = [GetText ('dryRunReplace', targetPath, asset['name'])]
            if archicadPort is not None:
                steps.insert (0, GetText ('dryRunQuit', archicadPort))
            if restartArchicad:
                steps.append (GetText ('dryRunRestart'))
            return GetText ('dryRun', GetText ('dryRunStepSeparator').join (steps))
        try:
            preparedPath = PrepareAddOnUpdate (downloadedFilePath, targetPath, workFolderPath)
            archicadLocation = None
            if archicadPort is not None:
                ReportStatus (GetText ('statusClosingArchicad'))
                # Asked before quitting: Archicad is started again from here.
                archicadLocation = GetArchicadLocation (archicadPort)
                AllowArchicadToComeToFront (updateTarget.archicadPid)
                # Raises when Archicad still runs: then nothing is replaced,
                # and Archicad is not started a second time.
                QuitArchicadAndWait (updateTarget, cancelEvent, OnWaitingForArchicad, setWaitingForQuit)
            # From here on every error is caught, so that Archicad is always
            # started again below, also when the replace failed.
            replaceErrorText = None
            replaceWarningText = None
            try:
                ReportStatus (GetText ('statusInstalling'))
                replaceWarningText = ReplaceAddOn (preparedPath, targetPath)
            except InstallerError as e:
                replaceErrorText = str (e)
            except Exception as e:
                replaceErrorText = GetText ('replaceFailed', targetPath, e)
        finally:
            RemoveNewAddOnCopy (targetPath)
        restartErrorText = None
        if restartArchicad:
            ReportStatus (GetText ('statusRestartingArchicad'))
            try:
                StartArchicad (archicadLocation)
            except Exception as e:
                restartErrorText = GetText ('restartFailed', e)
        resultTexts = [replaceErrorText or GetText ('updated', GetReleaseName (releaseInfo))]
        if replaceWarningText is not None:
            resultTexts.append (replaceWarningText)
        if restartArchicad:
            resultTexts.append (restartErrorText or GetText ('archicadWasStartedAgain' if replaceErrorText else 'archicadIsStartingAgain'))
        if replaceErrorText is not None and updateTarget.archicadWasQuit:
            resultTexts.append (GetText ('startUpdateAgain'))
        # Error texts may end without a period.
        resultText = ' '.join (text if text.endswith ('.') else text + '.' for text in resultTexts)
        if replaceErrorText is not None or restartErrorText is not None:
            raise InstallerError (resultText)
        if replaceWarningText is not None:
            raise InstallerWarning (resultText)
        return resultText
    finally:
        shutil.rmtree (workFolderPath, ignore_errors = True)
        if removesPendingMarker:
            RemovePendingMarker (updateTarget)


def UpdateAddOnWhenArchicadExits (updateTarget, releaseInfo, downloadedFilePath, workFolderPath, reportStatus, cancelEvent,
        onWaitingForArchicad):
    # Waiting mode of UpdateAddOn, after the download. Archicad is neither
    # asked to quit nor started again. onWaitingForArchicad (True) while it
    # waits makes the GUI's Cancel button (and closing its window) cancel
    # the wait. The add-on is prepared only after the wait, inside the lock:
    # its copy next to the add-on (<add-on>.new on Windows) is the one a
    # regular update of the same add-on uses too, which may run meanwhile.
    # The replacement is retried only briefly: every Archicad that runs the
    # same add-on file and registered in the marker has exited, so if the file
    # stays locked, an Archicad that did not register runs it, and the update
    # is given up. While it waits, the update is registered to be finished at
    # the next login, in case the computer is shut down with Archicad open.
    targetPath = updateTarget.addOnFilePath
    RegisterFinishAtNextLoginWin (updateTarget)
    try:
        onWaitingForArchicad (True)
        try:
            WaitForArchicadExit (updateTarget, cancelEvent, reportStatus)
            WaitWhileArchicadVersionRuns (updateTarget, cancelEvent, reportStatus)
        finally:
            onWaitingForArchicad (False)
        if IsCalledOff (updateTarget):
            raise UpdateCancelledError (GetText ('waitingCancelled'))
        return ReplaceAddOnAfterArchicadExited (updateTarget, releaseInfo, downloadedFilePath, workFolderPath, reportStatus)
    finally:
        UnregisterFinishAtNextLogin (updateTarget)


def ReplaceAddOnAfterArchicadExited (updateTarget, releaseInfo, downloadedFilePath, workFolderPath, reportStatus):
    targetPath = updateTarget.addOnFilePath
    reportStatus (GetText ('statusInstalling'))
    try:
        # One update per Archicad, held only while the add-on is replaced.
        with UpdateLock (updateTarget, False, isForReplacement = True):
            try:
                preparedPath = PrepareAddOnUpdate (downloadedFilePath, targetPath, workFolderPath)
                replaceWarningText = ReplaceAddOn (preparedPath, targetPath, WAITING_REPLACE_RETRY_TIMEOUT_SECONDS)
            finally:
                RemoveNewAddOnCopy (targetPath)
    except (UpdateRunningError, InstallerError) as e:
        raise InstallerError (GetText ('waitingReplaceFailed', str (e)))
    except Exception as e:
        raise InstallerError (GetText ('waitingReplaceFailed', GetText ('replaceFailed', targetPath, e)))
    resultText = GetText ('updated', GetReleaseName (releaseInfo)) + ' ' + GetText ('archicadNotStartedAgain')
    if replaceWarningText is not None:
        raise InstallerWarning (resultText + ' ' + replaceWarningText)
    return resultText


def RunConsoleUpdate (args):
    updateTarget = GetUpdateTarget (args)
    print (GetText ('consoleUpdating', updateTarget.version, updateTarget.addOnFilePath))
    with UpdateLock (updateTarget, args.dryRun) as setWaitingForQuit:
        releaseInfo = GetRequestedReleaseInfo (args)
        print (GetText ('latestRelease', releaseInfo.get ('tag_name', '?')))
        print (GetText ('statusDownloading'))
        try:
            print (UpdateAddOn (updateTarget, releaseInfo, args.dryRun, statusCallback = print, setWaitingForQuit = setWaitingForQuit))
        except InstallerWarning as e:
            print (e)
    return 0


def RunConsoleInstaller (args):
    try:
        if IsUpdateMode (args):
            return RunConsoleUpdate (args)
        installMode = GetInstallMode (args)
        if installMode == INSTALL_FOR_ALL_USERS and NeedsAdministratorForAllUsers (args):
            StartAsAdministratorWin (GetArgumentsForAllUsers (sys.argv[1:]))
            print (GetText ('startedAsAdministrator'))
            return 0
        if installMode == INSTALL_FOR_ME and not args.dryRun:
            CheckCanInstallForMe ()
        installations = GetTargetInstallations (args)
        if len (installations) == 0:
            raise InstallerError (GetText ('noArchicadFound', MANUAL_INSTALL_URL))
        print (GetText ('foundInstallations'))
        for installation in installations:
            installedVersion = GetInstalledTapirVersionOf (installation)
            if installedVersion is None:
                print ('  ' + GetText ('consoleInstallation', installation.version, installation.installPath))
            else:
                print ('  ' + GetText ('consoleInstallationWithTapir', installation.version, installation.installPath, installedVersion))
        if args.uninstall:
            exitCode = 0
            for installation in installations:
                if args.dryRun:
                    print (GetText ('wouldUninstall', installation.addOnsFolderPath))
                    continue
                try:
                    if UninstallTapir (installation, installMode):
                        if installMode == INSTALL_FOR_ME:
                            print (GetText ('uninstalledForMe', GetText ('archicadVersion', installation.version)))
                        else:
                            print (GetText ('uninstalled', installation.addOnsFolderPath))
                    else:
                        print (GetText ('notInstalledIn', installation.addOnsFolderPath))
                except InstallerError as e:
                    print (GetText ('consoleError', e), file = sys.stderr)
                    exitCode = 1
            return exitCode
        releaseInfo = GetRequestedReleaseInfo (args)
        print (GetText ('latestRelease', releaseInfo.get ('tag_name', '?')))
        exitCode = 0
        installedAny = False
        for installation in installations:
            # A version that cannot be installed now is skipped, the others
            # are installed. One that has the release's Tapir already is not
            # downloaded again, unless --reinstall asks for it.
            try:
                upToDatePath = None if args.reinstall else GetUpToDateTapirPath (installation, releaseInfo, installMode)
                if upToDatePath is not None:
                    print (KeepUpToDateAddOn (installation, releaseInfo, upToDatePath, args.dryRun, installMode = installMode))
                else:
                    print (DownloadAndInstallAddOn (installation, releaseInfo, args.dryRun, installMode = installMode))
                    installedAny = True
            except ArchicadNotStartedError:
                print (GetText ('consoleError', GetText ('startArchicadOnceConsole', installation.version)), file = sys.stderr)
                exitCode = EXIT_CODE_START_ARCHICAD_ONCE
            except (ArchicadRunningError, AllUsersTapirError) as e:
                print (GetText ('consoleError', e), file = sys.stderr)
                exitCode = exitCode or 1
        if not args.dryRun and exitCode == 0 and installedAny:
            print (GetText ('consoleDone'))
        return exitCode
    except InstallerError as e:
        print (GetText ('consoleError', e), file = sys.stderr)
        return 1


# The Tapir logo (branding/logo/png/tapir_logo_black_512.png on a light disc,
# so it reads on both light and dark window backgrounds), 80x80 PNG, embedded
# so that the installer stays a single file both from source and when bundled.
TAPIR_LOGO_PNG_BASE64 = (
    'iVBORw0KGgoAAAANSUhEUgAAAFAAAABQCAYAAACOEfKtAAAUxUlEQVR42uVdeXRdZbX/7f19596b'
    'oWnSmXYJtE0HCnSJKYqg9D1RESgPBaoyCArPV2GJiOvpczkV1nI9oag8RMUlyvCUsdIBfUoZxCLS'
    'Ak0pSYckTdKmLW1pmnuTtLnDOefb+/1xhwxt0zFNWvc/TdJzz/nO7+7f3vvbe599CAMvXFVVZaqr'
    'qxVAmP/jqaeeWuF53kiH6Aywm8mi00UxCZBToDTcqRQbZg8AOSeBMZQkoEPBO5jQpEwbVHitgb8u'
    'CIK2LVu2JHpc01ZVVVF1dbUDIAN5czRwp57PM2YstOvXrw8AKABMmjRpiqo3U41+mMDnqbgziaic'
    'iAEoVJE/FJr9pXuhRIUlZ38kqAoUSDBorZK+IaIrHEnNtqamxvzBM2bM8NavnxsCd8mJAiABYAAO'
    'AEZUVpaVOlzMli4h4Y8QYQoRQUWhUKiqFFDrXg/tZ23a4zjtxpWYQCBmZE+FBhF5VVSXlRZFnl+/'
    'fv3e3LEmp406VAHsBdzUU6aO8otwExNdqdAPEJGnqlDVQFUVUCZizn3maERURQASIhAReyACVH0A'
    'qwH9Q2mQebi2m+LHFMhjBaDJAzd69OjSYcMrviqCm5mpMktHERENARjK8nWgTIfmNNoxk0fElPtj'
    'vUAf8pN7H9yxY0ey75oHE0ACqixQHVRWVkaF6Ep19H1iPkNVsvRUVQwsaAcEE6oCoizNiSCKGiL8'
    'sChilq5fv94H4OUcmw4GgHn6hadWVs4war5HhGuggKi4HpQeCiKAKrMxOWh/Lw4/3Ly5vj4H4hF7'
    'a3MU4CkAOW3StC9a4t8Q4SPiXKjd5yUMHSGAWFWdiggxvx+MS8tGjIx3xNvW9HBaejw00ABwlZWV'
    'Uae8AES3EmBdGPrEHMEJICqSYWujBAQqev+I5obvVAPBkdjFw9TA2RZoce+bNm08CZ5mMteKcyqq'
    'Stmg94QQIrIQcarKbPiCZMXIc0adVvFSfGd8b+4eZSA00AMQnHbalDPY0hNE9H5xLgCRHWJ0PTyv'
    'LRIa63mibhWru7a5uXlj/l4P1ZYdouYhmDh16kxjeVEOvBBE3gkMXlYZmT1xLmAys8D22dOmnHlG'
    'FrzZ9hgBOJ+B5eHpp0+bRkJPgzDddWveySEEz7kwIPDZrOEzp06ZMglYHmbv/egobAC4U0+dfgp7'
    'soyJznbOBZTVvJNOVDU0xlpxUm2NXNLY2Nh6MMfCB9FOqaqq8kxEHjHMZ4tz4ckKXt65iHOhMVwV'
    'Cj88f/58zsWHdLhemGbMmOG1trYiVlTyUya+1okLcBKD14OTLOICY8wZNbXrShPx3S9XVlZ68Xhc'
    'DoPCsy2wPHzf5Ck3WPBDIs4SgQCiftS/kHLq+fOJymUFlNkEou6mlubGJwDYnvnM/gA0ANykSZOm'
    'KHsvQ3WCiAgdxGlYa3M5PAUzIwjCE94eMjMTsMUE0Ys2bqlt3p89NPsDtLISEdExDzDR+U76dxp5'
    'TUsk2pFOp+H7Prq6uhCNRsHMJ7I9ZFUJDNuRQuGoU04Z+6fW1tZ9aGz34zgcUHk5Mc11EgZEdMDt'
    'GTMjDEP4vo/Pzr0a/3b5ZYjFivD8smV4+plnIJI9pm92+QQKEiNOnM9srsmE4UIAS/tqIfXRPpo5'
    'c2ZRZ1dyNcFM1WxWxfSnealUCvN/8H18Zd6Xe9nD2752B5586mmMHj0Svh/0+r+e//Y81xAVR8RG'
    'VdeNrBj2werq6lQhXdY7jJltAEjn3uRXDZmpKk56gpfLJhc0LxKJIJlM4vLLL8NX5n0Z6XQayWQS'
    'yWQSRITRo0chDEM4l08JZj9nrUUkEkE0GkU0GkUkEoExDCLqdY0hJEbFiWE6M96+95YccKYvhRlY'
    'LpWVlaOd0DyFFhyuqhZunIngRBCGITr37AFE8MUbb4SqQkSyxzCjq6sLa9asgUiIIAiQTmfgnIOI'
    'QxiGhZyRYYbneQVAPc8DEUFE4JwbSlyGQKFCt0yfPv3Rurq6RD5OJgCoqqryqqurg0mnV34L1vx3'
    'NitOJu8EfN9HMplEEASw1qKiogIV5eW44ILzce+Cuws3TdmiBDKZDGpr1yLjZ7Ie2Q+QzmTQ1dWF'
    'zo5OtMXj2NXaip07dmD79h3Y+d57SCQSSKWy7IhEoojFugHNa+Yga6djZnUafrulqeknecwop44y'
    'e/bs4Tt37lrmFB90zrkgCEyejmPHjsFZZ56Jc845BzPPPguTKydj5IgRKC0t7RG+9LaP1va/VRYR'
    'ZDIZpNNp7NmzB9ve3Y6GhgbU1q7FuvXr0dy8CfF4HKpa0FBjTAFQETnO+KljNkZVVxoqv7ix8c09'
    'AIiqqqq81atXB9HiYZ8vLip+FIBnDNHYsWPpvPM+hE9+/BM4/4IP45Rx43qFJaqapeMBgub9UrBH'
    'zpeZQcwwzPuEO0EQYNu2bahevRqvv74Sq1ZVY3NLC7q6uuB5HmKxGKLRCET6X8OxRhBQYbaBOv3C'
    'pk31f6iqqvLsnDlztLq6GnOvvvrCsrJh0bLS0mDK1Cne7AsvxKRJEwuf9n0foppz293F7QMt3JiD'
    '52pVBKFIjp7ZNRIRjDGYOHEiJk6ciKuvugp79+7FW6tW4W9/exWv/eMfqKurR0dHO0pKSlBcUgoV'
    'QRAEAw0iqUIAjZGRizF79pLq5cuFVJXa29uHl5eXPwvgY7lEogcAmUwGIlKgzvEUESnYVc/zCl9I'
    'PJ7AipUrsWzZC3jp5b9i27vvorSkBKWlpXDOwTk3kGt1RGSgaAwD+dTWrY1N+brph0Tkr77vx3IL'
    'YGbuZXMGU7q9MiEajRTA3LChDn/+y/N46uln0NDQgJKSEpSUlMA5N5BrDpnYOJWrWpo3LiYACMPw'
    'VmPMLzKZTEBE3lAMbPNfZB4cYwwikewmaVdrKxY9uwi/eeRRNDc2o6S0GNFobECcjaoG1lpPRO7d'
    '1NTwX0ZVIwBuIaKZzjkxh2K8BlG4h9MJggBhGGL48DLMmjULV191JYqKS1Df0IDW1lZEIhF4nneM'
    'QVQlMBNIy8pKF1FnZ+fokpKSl5n57Ewm44wxZrApe7gF2u5A3oO1Bo2NTbjv/p9h8eIlCMMQFRUV'
    'CIIAIopjQC4hIhLVPSHcLMpkMmcy8yoiigZBAGPMoPI3v1PhnDc+THrBOUFRUQwA8H9//gvuvmcB'
    'ampqMHr0mGNHaYIjsGGEVzAzn2GtjYmIZNNfg5Z/AzOjqKgIxUVFiMVih+0IsgG8QSqVRiaTwWWX'
    'XoKnn3wC/37zzUgkEvB9H8fEQimUCKpsZ7K1dmo2JJNBy4qoKjzPQzqdxu9+/zjuuffHWP3224hE'
    'IkfkTT0vGz10JZMYN24sFtzzIzzws/9BJBLBnj17DrpLOkQrQyJyBjnnfsvMNw2W/VMFjGGkUinc'
    '+KWb8cILLyISjcKzFg8++HN85oorkMlkjjg5m6dsNBrFqlXV+NrXv4G6+nqMHjUKvu8f6S5GiJhV'
    'ZSWr6oTBjfEcjDFYvHQplr3wIsaNG4fRo0bBOYf77vsZUqkkrD1y2uW9diqVwqxZVXjmqcfx0Y+c'
    'j127diESiRwF6xRQHceqOrJ7q6KDQl8A2L59B6KRCAwzgiBAaWkp2tvbkUplwGyOOjC21iKZTGL8'
    '+PF45OHf4NJLLsF77+2CZ+2RgJjf0Q5nIiod7LgOAD7x8YsQ8SLY3RaHc4KtW7fiox+9AOXlw4/Z'
    'PjdvZ8uGleHBX/4cc+Zcil2tu4/EsVDWo6OEgiDYZK09PZPJ6GB54XzKasmS5/DT++5HR2c7Ljj/'
    'fNx153yMHDkCYRgeUwcXhiGi0SgymQyuv+FLeOWVVzAqZxMP8zo6JAAEAFFFNBJBKp1GOpVCRUVF'
    'IWU2UPFmUVER2traMPdz16CmZi1GjKg4XBCViSjds0gyaFTOZbIjnoeK8nL4vo8gCAbsetZapNNp'
    'jBw5Er/4+QMYO3Ysurr2wvO8Q7a3Ihqwqu4dSvtcEYGfs3kDHZcaY5BOp3HG9Gm4+0c/ROiy9R5j'
    '7MGpSwRmdDERtfX841DJvBwvMcYglUrhsssuwS3zvoxEIpFNFfS/hlxtFh1MRO/in0D6oyURwYUO'
    '37jj6zj33Cp0dHQcQuBOANFOZuamPKInagfBoSRj87nEA2lhEAQoKyvDt7/1LXiRyMEy20rZvv5m'
    'DsOwAQCdyC0YB9K4fPyYLUJFEYvFCkWoA8WIF130MXz6iivQ2dnZnxYqAGXmDSwiG8IwTDMzi4ie'
    'DMCFYQhmRnFxMSKRCBYtWoKv3X4H3nrrLRQVFR0wrZWvb3/99ttQUVEB3z9AAE8gVRBJWMOZTGYX'
    'M280xhARyYnY15cHRETgeR6KiorgnGDJ0j/immuvx+133IFHHn0MN9x4Ex773e8QjUZhrd2Hppzb'
    'Rk6pnIzPXn0V2tvb91f3FgKxqHSmVTeQqkZE5CFm/kImkwmNMd5Qp3LfToVIJFKg244dO7Bk6XNY'
    'smQpatauQ+D7KC0tRSwWw969e5FOp3H99dfhzu9/D+UV5UilUr3KBPldypYtW3Dxp+YgmUohEuku'
    'C6hKaNhaAK+5MH25JSI/DMM3ANwwlB1JXsvy6SfrWdhcvJZItGNNzTtYsuQ5vPTSy9i5c2dBE0uK'
    'i6GqyGQyKCoqQjQaxWOP/S/W1tZiwYK78YFzzkEQBPCDAJwroTIz4vEE8j25vVlJQkwQkRUtLS3t'
    'BAC+759njHlZRGLOOfAQ6YzsWYXLdoR5YM5u/BPxBOrq67H81dfw4ksvorZ2HTKZNMrKyhCNRvvt'
    'p/E8D4lEAqWlJfjmN/8T1117DYaXlQEA2triWLR4Ce6//wHEE3EUFxf39d7ZsmYoV7W0bFxMqkqJ'
    'RKKsoqJiMYB/9X1/0B5jUGS7FfJ08TyvV/a4tXU3amtrsWLlG3j99RVYu3YdEu3tiMaiKBs2DMYY'
    'hGGIg2XX8xnwTCaDzs5O/Mu/zMaXvngjAOBXv/o1Xl+xAsOGDUMsFoVzvZzNvoV1VfWIKPB9/wee'
    '593lZ7shLQ2AN1Forx13tpU7W2DgXENST+UXEdQ3NGB19dtYVV2N1WvWYNOmzdjT2QljLUqKiwu1'
    'k0MBri+INpcLjMfjiEajhc6yiooKAEAQhL2qeKoaGGM8QB9qnnDKrVi+XElVLQAXBMG5xpjnVHVM'
    'GIZ6ODTO4iC9hkb0vRHKRZ7MtN9WEVVFMpnEli1bULt2HVa/vQY1NbVo3pTt0nJhCGstYrFYIZOc'
    '7TmUo2ouyneSBUFQSKsd4MvINReZQJ27ftOmxmerqqo8UlVC9lH80Pf9xZ7nfTqTyYTMfNAddc/+'
    'FWttv8UaEUEQhgh8H5mMj66uvdj53nvYvLkFTU1NqKtvQFNTM7a/ux0dezqhovA8i2gkApsz7D2d'
    'yUAldg987u72togd9cn6+tf3AiBLRJoDESLyqIhcejAbmKeM53mIRqMAkNWerVsRj8exc+dOtMXj'
    '6NrThWQqiWQqhY6OTrQn2tEWb8Pu3W2Ix9vQ3t6BVCqdrYtYi1iu7bdi+PBum5hzAgPdsXrwL4UA'
    'hRO4hfX1r+/p2WCJHIAEgMMwXG6tPT+TyYgxhvt6MedcQdsy6TRWvvEm3njzLVSvXo3m5mbs2tWK'
    'ZCqJMAgL9MovgJnBhhHxPFjrwfNsoXVYeoQp3W10Q2dLTUysoo2xiDkv1+ILAGJzdkBV1RBRmE6n'
    '77HWLs0182i+gJIHIhaLoSuZxBNPPoVnFy3GO+/UoL2jA0yMaDSCSCSCsmFlMKZ7zkTellAu85wP'
    'LyTXb50/d8/jhlgQCgZDFL+sq6trQ4+nlqgPNenOO++k7373u3/2PO/idDrtrLUmzBlway1eeOFF'
    'LPjxT1BTUwtVoLi4qGDUewa7fTX3wJOIhrwUHnMYN2bEuStXruyVwe8LIBORdHV1zYrFYq8550wY'
    'hlxUVMSdnZ340d0L8NuHHwURUFpaOoj9ysdVfGZjSeXKpqaGfR60sfv6B2Uiqg6C4F7P877neV6w'
    'ZetW/uptt+OVV/6GMWPGFEKIkz8JK741XkRFHo/G7F+Qe7Shj2vZB0EDQLdv3z5i/Pjxf9rc0vKh'
    'z19zXVhXV2/Hjh0L3/f/GRLYh/ywIe8nsHTz5s0zEyZM2L3wyYX3zJt3a3rjxo08ZswY/WcBL2ew'
    'mYh8p/ydLHizLfbz5PqBLDnNnTvfW7jwLoweN/7hERUjrkun035/Dx6eZNQNjLGegn68qbHu25WV'
    'lbaxsdHHfkq//blCJiK58MILy7due3cZkf1g6MKQTqZhE/vfsIfGGOtE/rT5C9dcgbvuKsT0Bwiv'
    '+5O5BliYffgaZhkxT3TZuQn2JGXu/oZO7OM4+rWBvWWhA+Zzc3PzRiYzF8AmY4xV1fAkBC+wxlqF'
    'rhWrn82CN79f8A4n6LcAwtMqK8+z4CcVdPpJpYmKgI3xAKl15H2uZeO6Dfm5EQfN5hzGZTwAweTJ'
    '0z+gkCdANE1Eghy4J/zoJyfypiN3XW7+6rEe/ZTNLwKwTU11q8NAL4W6v+cKUKKq7gSEzkFVjbWe'
    'qPujxzInC152zNWhnuZwOwsFmGs6Ov4et3bcQi/iRjHzrGxN2QVEZE4I7LLj7zxmDpTwk9MaG+a9'
    'HY/vzeLRcljKcKTUKwxyPX3ylP8g4h+QYoKIC3PjPofquA4HVWVjrJI2OaX5WxrrH++xXjkSII7M'
    '7GYvatoT8bdKy4e/SGRHE/NZRCBoIWIfKrZRcul4Q2yYgMck9G9paW56JWfvFMd5BGjP4NLrTCR2'
    'DC8r+SMZqodgBhszJp/+yw+CxaAMoYVka7vEzIZV9R2Qu61ieNm9GzZs2IVBHkLb94twADBt2rRh'
    'fii3qdJNzDQ57+oGdwyy1Avo1y6TfHDbtm2pvms+GhnAQdxVo/yiPTcz0WeO3yBuIiLqHsRNqBZ1'
    'fygLgkf6DOJ2x/Kmj7XsdxS8tfQpVf4oQacQGajIAIyCd4BSg6i8KqrPlyeLn695r6arr+M71jc7'
    'QLLvywgmTJo0xQJnM9sPE+g8ETnr6F5GoFBogoG1SlgpEq5wRLU9X0ZQVVVlq6vnuBPpZQT7BOsH'
    'ex0GsTtLRWeg9+swSnKvw4ATCQxxF0g7kH0dRrMw1UFQYxCuD8Nwd0tLS3vPrefxeh3G/wNiJ8vD'
    '0Zj2nAAAAABJRU5ErkJggg=='
)


def IsTapirInstalled (addOnsFolderPath):
    return os.path.isdir (os.path.join (addOnsFolderPath, TAPIR_SUBFOLDER_NAME)) or len (GetStrayTapirAddOnPaths (addOnsFolderPath)) > 0


def ReadAddOnVersionWin (addOnFilePath):
    # The ProductVersion of the add-on's VERSIONINFO resource
    # (archicad-addon/Tools/CompileResources.py writes it from ADDON_VERSION).
    import ctypes
    import ctypes.wintypes
    versionDll = ctypes.WinDLL ('version', use_last_error = True)
    versionDll.GetFileVersionInfoSizeW.argtypes = [ctypes.wintypes.LPCWSTR, ctypes.POINTER (ctypes.wintypes.DWORD)]
    versionDll.GetFileVersionInfoSizeW.restype = ctypes.wintypes.DWORD
    versionDll.GetFileVersionInfoW.argtypes = [ctypes.wintypes.LPCWSTR, ctypes.wintypes.DWORD, ctypes.wintypes.DWORD, ctypes.c_void_p]
    versionDll.GetFileVersionInfoW.restype = ctypes.wintypes.BOOL
    versionDll.VerQueryValueW.argtypes = [ctypes.c_void_p, ctypes.wintypes.LPCWSTR, ctypes.POINTER (ctypes.c_void_p), ctypes.POINTER (ctypes.wintypes.UINT)]
    versionDll.VerQueryValueW.restype = ctypes.wintypes.BOOL
    size = versionDll.GetFileVersionInfoSizeW (addOnFilePath, None)
    if size == 0:
        return None
    buffer = ctypes.create_string_buffer (size)
    if not versionDll.GetFileVersionInfoW (addOnFilePath, 0, size, buffer):
        return None
    valuePointer = ctypes.c_void_p ()
    valueLength = ctypes.wintypes.UINT ()
    if not versionDll.VerQueryValueW (buffer, '\\StringFileInfo\\040904B0\\ProductVersion', ctypes.byref (valuePointer), ctypes.byref (valueLength)):
        return None
    if not valuePointer.value or valueLength.value == 0:
        return None
    return ctypes.wstring_at (valuePointer.value, valueLength.value).rstrip ('\0')


def ReadAddOnVersionMac (addOnBundlePath):
    # CFBundleShortVersionString of the bundle (archicad-addon/Tools/CMakeCommon.cmake
    # sets it to ADDON_VERSION).
    with open (os.path.join (addOnBundlePath, 'Contents', 'Info.plist'), 'rb') as plistFile:
        return plistlib.load (plistFile).get ('CFBundleShortVersionString')


def GetInstalledTapirVersion (addOnsFolderPath):
    # The version of the installed Tapir, or None when it cannot be read: older
    # add-ons carry none (on macOS their CFBundleShortVersionString is the
    # 4-part Archicad build, not the Tapir version).
    tapirFolderPath = os.path.join (addOnsFolderPath, TAPIR_SUBFOLDER_NAME)
    addOnPaths = GetStrayTapirAddOnPaths (tapirFolderPath) + GetStrayTapirAddOnPaths (addOnsFolderPath)
    for addOnPath in addOnPaths:
        try:
            version = ReadAddOnVersionMac (addOnPath) if IsUsingMacOS () else ReadAddOnVersionWin (addOnPath)
        except Exception:
            continue
        if isinstance (version, str) and re.fullmatch (r'\d+\.\d+\.\d+(-beta\.\d+)?', version):
            return version
    return None


def GetInstalledStatusText (addOnsFolderPath):
    version = GetInstalledTapirVersion (addOnsFolderPath)
    return GetText ('statusInstalled') if version is None else GetText ('statusInstalledVersion', version)


def ReadAddOnVersion (addOnPath):
    try:
        version = ReadAddOnVersionMac (addOnPath) if IsUsingMacOS () else ReadAddOnVersionWin (addOnPath)
    except Exception:
        return None
    return version if isinstance (version, str) and re.fullmatch (r'\d+\.\d+\.\d+(-beta\.\d+)?', version) else None


def IsTapirInstalledOf (installation):
    # Installed for the user or for all users.
    return GetInstalledAddOnPath (installation) is not None or IsTapirInstalled (installation.addOnsFolderPath)


def GetInstalledTapirVersionOf (installation):
    # The version of the user's own Tapir, else of the one for all users.
    perUserAddOnPath = GetInstalledAddOnPath (installation)
    if perUserAddOnPath is not None:
        version = ReadAddOnVersion (perUserAddOnPath)
        if version is not None:
            return version
    return GetInstalledTapirVersion (installation.addOnsFolderPath)


def GetInstalledStatusTextOf (installation):
    version = GetInstalledTapirVersionOf (installation)
    return GetText ('statusInstalled') if version is None else GetText ('statusInstalledVersion', version)


def ParseTapirVersion (text):
    # The numbers of a Tapir version or release tag, which compare in the order
    # the versions came out: (major, minor, patch, 1, 0) of a release ('1.7.0',
    # 'v1.7.0') and (major, minor, patch, 0, number) of a beta before it
    # ('1.7.0-beta.10962'); None for anything else (the 'latest' fallback tag).
    # The Add-On compares them the same way (Sources/TapirVersion.cpp).
    if not isinstance (text, str):
        return None
    match = re.fullmatch (r'v?(\d+)\.(\d+)\.(\d+)(?:-beta\.(\d+))?', text.strip ())
    if match is None:
        return None
    numbers = tuple (int (part) for part in match.groups ()[:3])
    return numbers + ((1, 0) if match.group (4) is None else (0, int (match.group (4))))


def IsUpdateAvailable (installedVersion, releaseTagName):
    # True only when both versions are known and the release is newer.
    installed = ParseTapirVersion (installedVersion)
    latest = ParseTapirVersion (releaseTagName)
    return installed is not None and latest is not None and latest > installed


def GetReleaseVersionText (releaseTagName):
    # The release tag without its 'v', as the add-on's version is written.
    return releaseTagName[1:] if ParseTapirVersion (releaseTagName) is not None and releaseTagName.startswith ('v') else releaseTagName


def EnableWindowsHighDpi ():
    # Without this Windows renders the window at 96 DPI and stretches it,
    # which makes every text blurry on high resolution displays.
    if not IsUsingWindows ():
        return
    try:
        import ctypes
        ctypes.windll.shcore.SetProcessDpiAwareness (1)
    except Exception:
        pass


def RunGuiInstaller (args):
    import tkinter
    import tkinter.font
    import tkinter.messagebox
    import webbrowser

    EnableWindowsHighDpi ()

    # Update mode shows the one add-on to update instead of the detected
    # installations, and starts as soon as the latest release is known.
    isUpdateMode = IsUpdateMode (args)
    isAutomatic = IS_AUTOMATIC

    # Colors follow the Tapir branding: charcoal on white, green accent.
    COLORS = {
        'window' : '#F4F5F7',
        'surface' : '#FFFFFF',
        'border' : '#E2E4E8',
        'borderSelected' : '#2E7D32',
        'text' : '#202225',
        'mutedText' : '#6B7078',
        'accent' : '#2E7D32',
        'accentHover' : '#256B29',
        'accentText' : '#FFFFFF',
        'secondary' : '#FFFFFF',
        'secondaryHover' : '#F0F1F3',
        'disabled' : '#C9CCD1',
        'disabledText' : '#FFFFFF',
        'progressTrack' : '#E8EAED',
        'success' : '#2E7D32',
        'successTint' : '#E7F3E8',
        'error' : '#C62828',
        'errorTint' : '#FDECEC',
        'busy' : '#0277BD',
        'busyTint' : '#E3F1FA',
        'warning' : '#9A5B00',
        'warningTint' : '#FFF3E0',
        'neutral' : '#5F6368',
        'neutralTint' : '#EEF0F2',
    }
    STATUS_COLORS = {
        'neutral' : ('neutral', 'neutralTint'),
        'busy' : ('busy', 'busyTint'),
        'success' : ('success', 'successTint'),
        'warning' : ('warning', 'warningTint'),
        'error' : ('error', 'errorTint'),
    }

    # Fonts are sized in points, so Tk scales them to the display DPI, but
    # pixel sizes are not scaled: Px converts the pixel sizes designed for
    # 96 DPI, so the layout grows with the text on high DPI Windows displays.
    # macOS scales the whole window itself, so the factor stays 1 there.
    uiScale = [1.0]
    # Windows, macOS, then Linux families of each language.
    CJK_FONT_FAMILIES = {
        'CHI' : ['Microsoft YaHei UI', 'PingFang SC', 'Noto Sans CJK SC'],
        'JPN' : ['Yu Gothic UI', 'Meiryo UI', 'Hiragino Sans', 'Noto Sans CJK JP'],
    }

    def Px (value):
        return int (round (value * uiScale[0]))

    def GetFontFamily (root):
        # Tk takes a glyph that the family lacks from another font, but
        # Chinese and Japanese share characters drawn differently, so their
        # texts get a family of their own language when there is one.
        availableFamilies = set (tkinter.font.families (root))
        for family in CJK_FONT_FAMILIES.get (LANGUAGE, []) + ['Segoe UI', 'SF Pro Text', 'Helvetica Neue', 'Inter', 'Cantarell', 'DejaVu Sans']:
            if family in availableFamilies:
                return family
        return tkinter.font.nametofont ('TkDefaultFont').actual ('family')

    class FlatButton (tkinter.Label):
        # tkinter.Button ignores background colors on macOS, so a label is
        # used to get the same flat look on both platforms.
        def __init__ (self, parent, text, command, font, style):
            tkinter.Label.__init__ (self, parent, text = text, font = font, padx = Px (18), pady = Px (7), cursor = 'hand2')
            self.command = command
            self.style = style
            self.isEnabled = True
            self.isHovered = False
            self.bind ('<Enter>', lambda event : self.SetHovered (True))
            self.bind ('<Leave>', lambda event : self.SetHovered (False))
            self.bind ('<ButtonRelease-1>', lambda event : self.OnClicked ())
            self.UpdateLook ()

        def SetEnabled (self, isEnabled):
            self.isEnabled = isEnabled
            self.configure (cursor = 'hand2' if isEnabled else 'arrow')
            self.UpdateLook ()

        def SetHovered (self, isHovered):
            self.isHovered = isHovered
            self.UpdateLook ()

        def OnClicked (self):
            if self.isEnabled:
                self.command ()

        def UpdateLook (self):
            if self.style == 'primary':
                if not self.isEnabled:
                    self.configure (bg = COLORS['disabled'], fg = COLORS['disabledText'], highlightthickness = 0)
                else:
                    self.configure (bg = COLORS['accentHover' if self.isHovered else 'accent'], fg = COLORS['accentText'], highlightthickness = 0)
            else:
                background = COLORS['secondaryHover'] if self.isHovered and self.isEnabled else COLORS['secondary']
                self.configure (bg = background, fg = COLORS['text'] if self.isEnabled else COLORS['disabled'],
                    highlightthickness = Px (1), highlightbackground = COLORS['border'], highlightcolor = COLORS['border'])

    class CheckBox (tkinter.Canvas):
        def __init__ (self, parent, background):
            tkinter.Canvas.__init__ (self, parent, width = Px (18), height = Px (18), bg = background, highlightthickness = 0, cursor = 'hand2')

        def Draw (self, isChecked, isEnabled):
            # Coordinates are designed for an 18 pixel box at 96 DPI.
            self.delete ('all')
            scale = uiScale[0]
            box = (scale, scale, 17 * scale, 17 * scale)
            if isChecked:
                color = COLORS['accent'] if isEnabled else COLORS['disabled']
                self.create_rectangle (*box, fill = color, outline = color)
                checkMark = [coordinate * scale for coordinate in (4.5, 9.5, 7.5, 12.5, 13.5, 5.5)]
                self.create_line (*checkMark, fill = COLORS['accentText'], width = 2 * scale, capstyle = 'round', joinstyle = 'round')
            else:
                self.create_rectangle (*box, fill = COLORS['surface'], outline = COLORS['disabled'], width = 1.5 * scale)

    class ProgressBar (tkinter.Canvas):
        def __init__ (self, parent):
            tkinter.Canvas.__init__ (self, parent, width = 1, height = Px (4), bg = COLORS['progressTrack'], highlightthickness = 0)
            self.fraction = 0.0
            self.bind ('<Configure>', lambda event : self.Draw ())

        def SetFraction (self, fraction):
            self.fraction = max (0.0, min (1.0, fraction))
            self.Draw ()

        def Draw (self):
            self.delete ('all')
            width = self.winfo_width ()
            if self.fraction > 0.0:
                self.create_rectangle (0, 0, int (width * self.fraction), Px (4), fill = COLORS['busy'], width = 0)

    class InstallationRow:
        def __init__ (self, app, parent, installation):
            self.app = app
            self.installation = installation
            self.isSelected = True
            self.card = tkinter.Frame (parent, bg = COLORS['surface'], highlightthickness = Px (1), cursor = 'arrow' if isUpdateMode else 'hand2')
            self.card.pack (fill = 'x', pady = (0, Px (8)))
            contentFrame = tkinter.Frame (self.card, bg = COLORS['surface'])
            contentFrame.pack (fill = 'x', padx = Px (14), pady = Px (11))
            self.checkBox = CheckBox (contentFrame, COLORS['surface'])
            if not isUpdateMode:
                self.checkBox.pack (side = 'left', padx = (0, Px (12)))
            textFrame = tkinter.Frame (contentFrame, bg = COLORS['surface'])
            textFrame.pack (side = 'left', fill = 'x', expand = True)
            self.titleLabel = tkinter.Label (textFrame, text = GetText ('archicadVersion', installation.version),
                font = app.fonts['cardTitle'], bg = COLORS['surface'], fg = COLORS['text'], anchor = 'w')
            self.titleLabel.pack (fill = 'x')
            self.pathLabel = tkinter.Label (textFrame, text = installation.addOnFilePath if isUpdateMode else self.GetTargetPath (),
                font = app.fonts['small'], bg = COLORS['surface'], fg = COLORS['mutedText'], anchor = 'w')
            self.pathLabel.pack (fill = 'x')
            # The update statuses are longer ("Restarting Archicad..."). The
            # width counts characters; SetStatus widens it for a longer text.
            self.statusWidth = 19 if isUpdateMode else 17
            self.canInstall = True
            self.installedVersion = None
            self.statusLabel = tkinter.Label (contentFrame, font = app.fonts['badge'], width = self.statusWidth, padx = Px (6), pady = Px (3))
            self.statusLabel.pack (side = 'right', padx = (Px (12), 0))
            # The bar is always packed, so the card does not change height when
            # it appears; it is only invisible while there is no progress.
            self.progressBar = ProgressBar (self.card)
            self.progressBar.pack (fill = 'x', side = 'bottom')
            if isUpdateMode:
                self.SetStatus (GetText ('statusReadyToUpdate'), 'neutral')
                self.UpdateLook ()
                return
            for widget in [self.card, contentFrame, self.checkBox, textFrame, self.titleLabel, self.pathLabel]:
                widget.bind ('<Button-1>', lambda event : self.Toggle ())
            self.ShowInstalledStatus ()
            self.UpdateLook ()

        def GetTargetPath (self):
            # Where the chosen install mode puts the add-on.
            if self.app.installMode == INSTALL_FOR_ME:
                return os.path.dirname (GetPerUserAddOnPath (self.installation.version))
            return self.installation.addOnsFolderPath

        def ShowInstalledStatus (self):
            self.isInstalled = IsTapirInstalledOf (self.installation)
            if self.isInstalled:
                self.installedVersion = GetInstalledTapirVersionOf (self.installation)
                self.SetStatus (GetInstalledStatusTextOf (self.installation), 'success')
            else:
                self.SetStatus (GetText ('statusNotInstalled'), 'neutral')

        def ShowInstallMode (self):
            self.pathLabel.configure (text = self.GetTargetPath ())

        def Toggle (self):
            if self.app.isWorking:
                return
            self.isSelected = not self.isSelected
            self.UpdateLook ()
            self.app.UpdateButtonStates ()

        def SetSelected (self, isSelected):
            self.isSelected = isSelected
            self.UpdateLook ()

        def UpdateLook (self):
            borderColor = COLORS['borderSelected'] if self.isSelected else COLORS['border']
            self.card.configure (highlightbackground = borderColor, highlightcolor = borderColor)
            self.checkBox.Draw (self.isSelected, not self.app.isWorking)

        def SetStatus (self, statusText, kind, progressFraction = None):
            foreground, background = STATUS_COLORS[kind]
            # The width counts digits: a Chinese or Japanese character is
            # about two of them wide.
            badgeFont = self.app.fonts['badge']
            textWidth = -(-badgeFont.measure (statusText) // badgeFont.measure ('0'))
            self.statusLabel.configure (text = statusText, fg = COLORS[foreground], bg = COLORS[background], width = max (self.statusWidth, textWidth))
            if progressFraction is None:
                self.progressBar.configure (bg = COLORS['surface'])
                self.progressBar.SetFraction (0.0)
            else:
                self.progressBar.configure (bg = COLORS['progressTrack'])
                self.progressBar.SetFraction (progressFraction)

    class InstallerApp (tkinter.Tk):
        def __init__ (self):
            tkinter.Tk.__init__ (self)
            if IsUsingWindows ():
                uiScale[0] = max (1.0, self.winfo_fpixels ('1i') / 96.0)
            self.title (GetText ('installerTitle'))
            self.configure (bg = COLORS['window'])
            self.minsize (Px (560), 0 if isUpdateMode else Px (400))
            if isUpdateMode:
                self.resizable (True, False)
            self.rows = []
            self.releaseInfo = None
            self.isWorking = False
            self.canUpdateAgain = True
            # Set while the update waits for Archicad to quit: then the Close
            # button cancels the wait.
            self.isWaitingForArchicad = False
            self.wasMinimizedForWaiting = False
            self.cancelEvent = None
            try:
                self.installMode = GetInstallMode (args)
            except InstallerError:
                self.installMode = INSTALL_FOR_ME

            family = GetFontFamily (self)
            self.fonts = {
                'title' : tkinter.font.Font (self, family = family, size = 15, weight = 'bold'),
                'body' : tkinter.font.Font (self, family = family, size = 10),
                'bodyBold' : tkinter.font.Font (self, family = family, size = 10, weight = 'bold'),
                'cardTitle' : tkinter.font.Font (self, family = family, size = 11, weight = 'bold'),
                'small' : tkinter.font.Font (self, family = family, size = 9),
                'badge' : tkinter.font.Font (self, family = family, size = 9, weight = 'bold'),
                'section' : tkinter.font.Font (self, family = family, size = 8, weight = 'bold'),
                'link' : tkinter.font.Font (self, family = family, size = 9, underline = True),
            }

            # Header
            headerFrame = tkinter.Frame (self, bg = COLORS['surface'])
            headerFrame.pack (fill = 'x')
            headerContentFrame = tkinter.Frame (headerFrame, bg = COLORS['surface'])
            headerContentFrame.pack (fill = 'x', padx = Px (24), pady = Px (18))
            try:
                # Keep a reference, otherwise Tk drops the image.
                # The embedded logo is 80 pixels: halved for 40 pixels at 96 DPI,
                # used as it is from 150% display scaling.
                self.windowIconImage = tkinter.PhotoImage (data = TAPIR_LOGO_PNG_BASE64)
                # The title bar and the taskbar show the Tapir logo instead of
                # the Tk feather (the executable's own icon is set by PyInstaller).
                self.iconphoto (True, self.windowIconImage)
                self.logoImage = self.windowIconImage
                if uiScale[0] < 1.5:
                    self.logoImage = self.logoImage.subsample (2, 2)
                tkinter.Label (headerContentFrame, image = self.logoImage, bg = COLORS['surface']).pack (side = 'left', padx = (0, Px (14)))
            except tkinter.TclError:
                # PNG support requires Tk 8.6; the logo is only decoration.
                pass
            titleFrame = tkinter.Frame (headerContentFrame, bg = COLORS['surface'])
            titleFrame.pack (side = 'left', fill = 'x', expand = True)
            tkinter.Label (titleFrame, text = GetText ('installerTitle'), font = self.fonts['title'], bg = COLORS['surface'], fg = COLORS['text'], anchor = 'w').pack (fill = 'x')
            self.releaseLabel = tkinter.Label (titleFrame, text = GetText ('checkingRelease'), font = self.fonts['body'],
                bg = COLORS['surface'], fg = COLORS['mutedText'], anchor = 'w')
            self.releaseLabel.pack (fill = 'x')
            tkinter.Frame (self, bg = COLORS['border'], height = Px (1)).pack (fill = 'x')

            # Body
            bodyFrame = tkinter.Frame (self, bg = COLORS['window'])
            self.installModeVariable = tkinter.StringVar (self, value = self.installMode)
            self.installModeButtons = []
            if not isUpdateMode:
                tkinter.Label (bodyFrame, text = GetText ('sectionInstallFor'), font = self.fonts['section'], bg = COLORS['window'],
                    fg = COLORS['mutedText'], anchor = 'w').pack (fill = 'x', pady = (0, Px (4)))
                modeFrame = tkinter.Frame (bodyFrame, bg = COLORS['window'])
                modeFrame.pack (fill = 'x', pady = (0, Px (14)))
                for modeValue, modeTextKey in [(INSTALL_FOR_ME, 'installForMe'), (INSTALL_FOR_ALL_USERS, 'installForAllUsers')]:
                    modeButton = tkinter.Radiobutton (modeFrame, text = GetText (modeTextKey), value = modeValue, variable = self.installModeVariable,
                        command = self.OnInstallModeChanged, font = self.fonts['body'], bg = COLORS['window'], fg = COLORS['text'],
                        activebackground = COLORS['window'], selectcolor = COLORS['surface'], anchor = 'w', highlightthickness = 0)
                    modeButton.pack (fill = 'x')
                    self.installModeButtons.append (modeButton)
            sectionFrame = tkinter.Frame (bodyFrame, bg = COLORS['window'])
            sectionFrame.pack (fill = 'x', pady = (0, Px (8)))
            tkinter.Label (sectionFrame, text = GetText ('sectionUpdate' if isUpdateMode else 'sectionInstallations'), font = self.fonts['section'], bg = COLORS['window'], fg = COLORS['mutedText']).pack (side = 'left')
            self.selectAllLabel = tkinter.Label (sectionFrame, text = '', font = self.fonts['link'], bg = COLORS['window'], fg = COLORS['accent'], cursor = 'hand2')
            if not isUpdateMode:
                self.selectAllLabel.pack (side = 'right')
            self.selectAllLabel.bind ('<Button-1>', lambda event : self.OnSelectAllClicked ())
            self.listFrame = tkinter.Frame (bodyFrame, bg = COLORS['window'])
            self.listFrame.pack (fill = 'both', expand = True)
            if isUpdateMode:
                self.rowsFrame = self.listFrame
            else:
                self.rowsFrame = self.CreateScrollableList (self.listFrame)
            self.messageLabel = tkinter.Label (self.rowsFrame, text = GetText ('preparingUpdate' if isUpdateMode else 'detectingInstallations'), font = self.fonts['body'],
                bg = COLORS['window'], fg = COLORS['mutedText'], anchor = 'w', justify = 'left')
            self.messageLabel.pack (fill = 'x', pady = Px (10))
            self.resultLabel = tkinter.Label (bodyFrame, text = '', font = self.fonts['body'], anchor = 'w', justify = 'left', padx = Px (12), pady = Px (9), bg = COLORS['window'])

            # Reserve the footer before giving the remaining space to the body.
            footerFrame = tkinter.Frame (self, bg = COLORS['surface'])
            footerFrame.pack (side = 'bottom', fill = 'x')
            tkinter.Frame (self, bg = COLORS['border'], height = Px (1)).pack (side = 'bottom', fill = 'x')
            bodyFrame.pack (fill = 'both', expand = True, padx = Px (24), pady = (Px (18), Px (10)))
            footerContentFrame = tkinter.Frame (footerFrame, bg = COLORS['surface'])
            footerContentFrame.pack (fill = 'x', padx = Px (24), pady = Px (14))
            self.selectionLabel = tkinter.Label (footerContentFrame, text = '', font = self.fonts['small'], bg = COLORS['surface'], fg = COLORS['mutedText'])
            if not isUpdateMode:
                self.selectionLabel.pack (side = 'left')
            self.installButton = FlatButton (footerContentFrame, GetText ('buttonUpdate' if isUpdateMode else 'buttonInstall'), self.OnInstallClicked, self.fonts['bodyBold'], 'primary')
            self.installButton.pack (side = 'right')
            self.uninstallButton = FlatButton (footerContentFrame, GetText ('buttonUninstall'), self.OnUninstallClicked, self.fonts['body'], 'secondary')
            if not isUpdateMode:
                self.uninstallButton.pack (side = 'right', padx = (0, Px (8)))
            self.closeButton = FlatButton (footerContentFrame, GetText ('buttonClose'), self.OnCloseClicked, self.fonts['body'], 'secondary')
            if isUpdateMode:
                # Wide enough for Cancel too (while waiting for Archicad), so
                # that the button does not move. The width counts digits.
                textWidth = max (self.fonts['body'].measure (text) for text in [GetText ('buttonClose'), GetText ('buttonCancel')])
                digitWidth = self.fonts['body'].measure ('0')
                self.closeButton.configure (width = (textWidth + digitWidth - 1) // digitWidth)
            self.closeButton.pack (side = 'right', padx = (0, Px (8)))
            self.bind ('<Return>', lambda event : self.installButton.OnClicked ())
            self.bind ('<Escape>', lambda event : self.closeButton.OnClicked ())
            if isUpdateMode:
                # Closing the window in the middle of the update could leave
                # Archicad closed, or the add-on half replaced.
                self.protocol ('WM_DELETE_WINDOW', self.OnCloseRequested)
                if IsUsingMacOS ():
                    self.createcommand ('::tk::mac::Quit', self.OnMacQuitRequested)
            self.UpdateButtonStates ()
            if isAutomatic:
                # Nobody asked for this update just now: the window is never shown.
                self.withdraw ()

            threading.Thread (target = self.InitializeInBackground, daemon = True).start ()

        def CreateScrollableList (self, parent):
            self.preferredListHeight = self.winfo_screenheight ()
            canvas = tkinter.Canvas (parent, bg = COLORS['window'], highlightthickness = 0, width = 1, height = 1)
            scrollbar = tkinter.Scrollbar (parent, command = canvas.yview)
            canvas.pack (side = 'left', fill = 'both', expand = True)
            rows = tkinter.Frame (canvas, bg = COLORS['window'])
            window = canvas.create_window (0, 0, window = rows, anchor = 'nw')

            def OnRowsChanged (event):
                height = min (rows.winfo_reqheight (), self.preferredListHeight)
                canvas.configure (width = rows.winfo_reqwidth (), height = height, scrollregion = canvas.bbox (window))

            def OnScroll (first, last):
                scrollbar.set (first, last)
                if float (first) == 0 and float (last) == 1:
                    scrollbar.pack_forget ()
                elif not scrollbar.winfo_manager ():
                    scrollbar.pack (side = 'right', fill = 'y', before = canvas)

            def OnMouseWheel (event):
                if scrollbar.winfo_manager ():
                    steps = int (event.delta / 120) if IsUsingWindows () else event.delta
                    canvas.yview_scroll (-steps, 'units')

            rows.bind ('<Configure>', OnRowsChanged)
            canvas.bind ('<Configure>', lambda event : canvas.itemconfigure (window, width = event.width))
            canvas.configure (yscrollcommand = OnScroll)
            self.bind ('<MouseWheel>', OnMouseWheel)
            return rows

        def RunOnUiThread (self, function):
            self.after (0, function)

        def OnCloseRequested (self):
            # Does what the Close button does: closes the window, or cancels
            # the wait for Archicad, and is ignored during the rest of the work.
            self.closeButton.OnClicked ()

        def IsWaitingForArchicadExit (self):
            # The waiting mode, while it waits for Archicad to close by itself.
            return (isUpdateMode and self.isWaitingForArchicad and len (self.rows) > 0
                and self.rows[0].installation.waitForArchicadExit)

        def OnMacQuitRequested (self):
            # macOS asks the installer to quit when the user logs out or shuts
            # down, often before Archicad has exited: the update is then
            # finished at the next login, and the logout is not held up by a
            # question.
            if self.IsWaitingForArchicadExit () and not self.cancelEvent.is_set ():
                RegisterFinishAtNextLoginMac (self.rows[0].installation)
                self.destroy ()
                return
            self.OnCloseRequested ()

        def OnCloseClicked (self):
            if not self.isWorking:
                self.destroy ()
                return
            # The waiting installer stays open while Archicad runs, maybe for
            # days, so closing its window by mistake must not cancel the
            # update without asking.
            if self.IsWaitingForArchicadExit () and not tkinter.messagebox.askyesno (INSTALLER_TITLE, GetText ('confirmCancelWaiting'),
                    icon = 'warning', default = 'no', parent = self):
                return
            # The button is only enabled while waiting for Archicad to quit.
            # If Archicad quits meanwhile, the update still goes on.
            self.cancelEvent.set ()
            self.rows[0].SetStatus (GetText ('statusCancelling'), 'busy', 1.0)
            self.UpdateButtonStates ()

        def ShowWaitingForArchicad (self, isWaiting):
            self.isWaitingForArchicad = isWaiting
            if isWaiting:
                # The waiting mode waits for Archicad to close by itself.
                isWaitingForExit = isUpdateMode and len (self.rows) > 0 and self.rows[0].installation.waitForArchicadExit
                self.ShowResult (GetText ('waitingForArchicadExitHint' if isWaitingForExit else 'waitingForArchicadHint'), 'busy')
                if isWaitingForExit and not self.wasMinimizedForWaiting and not isAutomatic:
                    # Out of the way while the user works on: the window only
                    # matters once Archicad closes.
                    self.wasMinimizedForWaiting = True
                    self.iconify ()
            else:
                self.resultLabel.pack_forget ()
            self.UpdateButtonStates ()

        def InitializeInBackground (self):
            try:
                if isUpdateMode:
                    # No detection: the Add-On tells which add-on to update.
                    installations = [GetUpdateTarget (args)]
                else:
                    installations = DetectArchicadInstallations (args.mockRootPath)
                self.RunOnUiThread (lambda : self.ShowInstallations (installations))
            except InstallerError as e:
                updateErrorText = str (e)
                self.RunOnUiThread (lambda : self.ShowDetectionError (updateErrorText))
            except Exception as e:
                errorText = GetText ('detectionFailed', e)
                self.RunOnUiThread (lambda : self.ShowDetectionError (errorText))
            try:
                releaseInfo = GetRequestedReleaseInfo (args)
                self.RunOnUiThread (lambda : self.ShowReleaseInfo (releaseInfo))
            except InstallerError as e:
                # 'e' is unbound once the except block ends, so the message is
                # captured before the lambda runs later on the UI thread.
                releaseErrorText = str (e)
                self.RunOnUiThread (lambda : self.ShowReleaseError (releaseErrorText))

        def ShowEmptyList (self, message):
            self.messageLabel.configure (text = message, wraplength = Px (480))
            self.messageLabel.pack (fill = 'x', pady = Px (10))
            manualLabel = tkinter.Label (self.rowsFrame, text = GetText ('showManualInstructions'), font = self.fonts['link'],
                bg = COLORS['window'], fg = COLORS['accent'], cursor = 'hand2', anchor = 'w')
            manualLabel.pack (fill = 'x')
            manualLabel.bind ('<Button-1>', lambda event : webbrowser.open (MANUAL_INSTALL_URL))

        def ShowInstallations (self, installations):
            if not installations:
                self.ShowEmptyList (GetText ('noArchicadOnComputer'))
                return
            self.messageLabel.pack_forget ()
            if not isUpdateMode:
                # The window is already open while detection runs. Leave room
                # for the taskbar even when the OS cascades it down the screen.
                screenHeight = self.winfo_screenheight ()
                margin = screenHeight // 12
                available = screenHeight - margin - max (self.winfo_rooty (), margin)
                if available < self.winfo_reqheight () + Px (90):
                    # Move up only if even a single card would barely fit.
                    if self.state () == 'normal':
                        self.geometry ('+{0}+0'.format (self.winfo_x ()))
                    available = screenHeight - 2 * margin
                # Limit only the list's requested height. A window maximum
                # would also constrain manual resizing and OS maximization.
                fixedHeight = self.winfo_reqheight () - self.listFrame.winfo_reqheight ()
                self.preferredListHeight = max (Px (90), available - fixedHeight)
            for installation in installations:
                self.rows.append (InstallationRow (self, self.rowsFrame, installation))
            self.UpdateButtonStates ()

        def GiveUpAutomaticUpdate (self):
            # An automatic update that cannot start ends unseen; the Add-On
            # tries again at a later start of Archicad.
            if args.pendingMarkerPath is not None:
                RemovePathQuietly (args.pendingMarkerPath)
            self.destroy ()

        def ShowDetectionError (self, errorText):
            if isAutomatic:
                self.GiveUpAutomaticUpdate ()
                return
            self.messageLabel.configure (text = errorText, fg = COLORS['error'], wraplength = Px (480))
            self.UpdateButtonStates ()

        def FilterInstallations (self, releaseInfo):
            # Keep existing copies removable even when their version is
            # unreadable or this release lacks an asset for the platform.
            hiddenVersions = set ()
            for row in self.rows:
                row.canInstall = FindAssetForVersion (releaseInfo, row.installation.version) is not None
                if row.canInstall:
                    continue
                if row.isInstalled:
                    row.SetStatus (GetText ('statusUninstallOnly'), 'warning')
                else:
                    hiddenVersions.add (row.installation.version)
                    # An offline uninstall may still be posting status updates.
                    row.card.pack_forget ()
            self.rows = [row for row in self.rows if row.canInstall or row.isInstalled]
            if hiddenVersions and not self.rows:
                versions = ', '.join (str (version) for version in sorted (hiddenVersions))
                self.ShowEmptyList (GetText ('unsupportedArchicad', versions))
                self.selectionLabel.configure (text = '')
                self.selectAllLabel.configure (text = '')

        def ShowReleaseInfo (self, releaseInfo):
            self.releaseInfo = releaseInfo
            tagName = releaseInfo.get ('tag_name', '?')
            releaseText = GetText ('latestRelease', tagName)
            if not isUpdateMode:
                self.FilterInstallations (releaseInfo)
                # Marks the installations whose Tapir is older than the
                # release; Install updates them.
                outdatedRows = [row for row in self.rows if row.canInstall and IsUpdateAvailable (row.installedVersion, tagName)]
                for row in outdatedRows:
                    row.SetStatus (GetText ('statusUpdateAvailable', row.installedVersion, GetReleaseVersionText (tagName)), 'warning')
                if len (outdatedRows) > 0:
                    releaseText = GetText ('latestReleaseWithUpdates', tagName, len (outdatedRows))
            self.releaseLabel.configure (text = releaseText)
            self.UpdateButtonStates ()
            if isUpdateMode:
                # The Add-On has already asked the user to confirm the update.
                self.OnInstallClicked ()

        def ShowReleaseError (self, errorText):
            if isAutomatic:
                self.GiveUpAutomaticUpdate ()
                return
            if not isUpdateMode:
                self.FilterInstallations (CreateFallbackReleaseInfo ())
            self.releaseLabel.configure (text = errorText, fg = COLORS['error'], wraplength = Px (440), justify = 'left')
            self.UpdateButtonStates ()

        def ShowResult (self, resultText, kind):
            foreground, background = STATUS_COLORS[kind]
            wrapLength = Px (480)
            if isUpdateMode:
                # The update window is wider: it shows the full add-on path.
                wrapLength = max (wrapLength, self.rowsFrame.winfo_width () - Px (24))
            self.resultLabel.configure (text = resultText, fg = COLORS[foreground], bg = COLORS[background], wraplength = wrapLength)
            self.resultLabel.pack (side = 'bottom', before = self.listFrame, fill = 'x', pady = (Px (4), 0))

        def UpdateButtonStates (self):
            selectedCount = len (self.GetSelectedRows ())
            canInstall = any (row.canInstall for row in self.GetSelectedRows ()) and self.releaseInfo is not None and not self.isWorking and self.canUpdateAgain
            self.installButton.SetEnabled (canInstall)
            self.uninstallButton.SetEnabled (selectedCount > 0 and not self.isWorking)
            canCancel = self.isWaitingForArchicad and not self.cancelEvent.is_set ()
            self.closeButton.configure (text = GetText ('buttonCancel' if self.isWaitingForArchicad else 'buttonClose'))
            self.closeButton.SetEnabled (not self.isWorking or canCancel)
            if len (self.rows) > 0:
                self.selectionLabel.configure (text = GetText ('selectedCount', selectedCount, len (self.rows)))
                self.selectAllLabel.configure (text = GetText ('selectNone' if selectedCount == len (self.rows) else 'selectAll'))
            for row in self.rows:
                row.UpdateLook ()
            for modeButton in self.installModeButtons:
                modeButton.configure (state = 'disabled' if self.isWorking else 'normal')

        def OnInstallModeChanged (self):
            if self.isWorking:
                self.installModeVariable.set (self.installMode)
                return
            self.installMode = self.installModeVariable.get ()
            self.resultLabel.pack_forget ()
            for row in self.rows:
                row.ShowInstallMode ()

        def CanWorkInInstallMode (self):
            # "For all users" on Windows starts the installer again as
            # administrator, which then shows its own window, and "for me"
            # does not run as administrator. Returns whether this window may
            # do the work.
            if self.installMode == INSTALL_FOR_ME:
                try:
                    CheckCanInstallForMe ()
                except InstallerError as e:
                    self.ShowResult (str (e), 'error')
                    return False
                return True
            if not NeedsAdministratorForAllUsers (args):
                return True
            try:
                StartAsAdministratorWin (GetArgumentsForAllUsers (sys.argv[1:]))
            except InstallerError as e:
                self.ShowResult (str (e), 'error')
                return False
            self.destroy ()
            return False

        def AskRetryOrSkip (self, text):
            # Called from a work thread: shows the text with Retry and Skip
            # this version, and returns True for Retry.
            answer = { 'retry' : False }
            answered = threading.Event ()

            def Show ():
                dialog = tkinter.Toplevel (self)
                dialog.title (GetText ('installerTitle'))
                dialog.configure (bg = COLORS['surface'])
                dialog.resizable (False, False)
                dialog.transient (self)
                tkinter.Label (dialog, text = text, font = self.fonts['body'], bg = COLORS['surface'], fg = COLORS['text'],
                    wraplength = Px (420), justify = 'left', anchor = 'w').pack (fill = 'x', padx = Px (20), pady = (Px (18), Px (14)))
                buttonFrame = tkinter.Frame (dialog, bg = COLORS['surface'])
                buttonFrame.pack (fill = 'x', padx = Px (20), pady = (0, Px (16)))

                def Answer (isRetry):
                    answer['retry'] = isRetry
                    dialog.destroy ()
                    answered.set ()

                FlatButton (buttonFrame, GetText ('buttonRetry'), lambda : Answer (True), self.fonts['bodyBold'], 'primary').pack (side = 'right')
                FlatButton (buttonFrame, GetText ('buttonSkipVersion'), lambda : Answer (False), self.fonts['body'], 'secondary').pack (side = 'right', padx = (0, Px (8)))
                dialog.protocol ('WM_DELETE_WINDOW', lambda : Answer (False))
                dialog.bind ('<Return>', lambda event : Answer (True))
                dialog.bind ('<Escape>', lambda event : Answer (False))
                try:
                    dialog.grab_set ()
                except tkinter.TclError:
                    pass

            self.RunOnUiThread (Show)
            answered.wait ()
            return answer['retry']

        def RunWithRetry (self, row, work):
            # Runs work () until it succeeds, asking Retry or Skip this version
            # while Archicad runs or has no add-on list yet. Raises
            # InstallerError with the skipped text when skipped.
            while True:
                try:
                    return work ()
                except (ArchicadRunningError, ArchicadNotStartedError) as e:
                    self.SetRowStatus (row, GetText ('statusWaitingForArchicad'), 'warning')
                    if not self.AskRetryOrSkip (str (e)):
                        raise InstallerError (str (e) + ' ' + GetText ('skippedVersion', row.installation.version))
                    self.SetRowStatus (row, GetText ('statusInstalling'), 'busy', 1.0)

        def OnSelectAllClicked (self):
            if self.isWorking or len (self.rows) == 0:
                return
            selectAll = len (self.GetSelectedRows ()) != len (self.rows)
            for row in self.rows:
                row.SetSelected (selectAll)
            self.UpdateButtonStates ()

        def SetRowStatus (self, row, statusText, kind = 'neutral', progressFraction = None):
            self.RunOnUiThread (lambda : row.SetStatus (statusText, kind, progressFraction))

        def GetSelectedRows (self):
            return [row for row in self.rows if row.isSelected]

        def OnInstallClicked (self):
            if isUpdateMode:
                self.StartWork (self.UpdateInBackground, self.GetSelectedRows ())
            else:
                selectedRows = [row for row in self.GetSelectedRows () if row.canInstall]
                if selectedRows and self.CanWorkInInstallMode ():
                    self.StartWork (self.InstallInBackground, selectedRows)

        def OnUninstallClicked (self):
            if len (self.GetSelectedRows ()) > 0 and self.CanWorkInInstallMode ():
                self.StartWork (self.UninstallInBackground, self.GetSelectedRows ())

        def StartWork (self, workFunction, selectedRows):
            if len (selectedRows) == 0:
                return
            self.isWorking = True
            self.resultLabel.pack_forget ()
            self.UpdateButtonStates ()
            threading.Thread (target = workFunction, args = (selectedRows,), daemon = True).start ()

        def InstallInBackground (self, selectedRows):
            # The downloads run in parallel, but the installs take turns: on
            # macOS each one may ask for the administrator password, and
            # parallel password dialogs would be confusing.
            installLock = threading.Lock ()
            errorTexts = [None] * len (selectedRows)
            installMode = self.installMode

            def InstallRow (rowIndex, row):
                try:
                    self.SetRowStatus (row, GetText ('statusDownloading'), 'busy', 0.0)
                    def progressCallback (downloadedSize, totalSize):
                        if totalSize > 0:
                            self.SetRowStatus (row, GetText ('statusDownloadingPercent', int (downloadedSize * 100 / totalSize)), 'busy', downloadedSize / totalSize)
                    asset = FindAssetForVersion (self.releaseInfo, row.installation.version)
                    if asset is None:
                        raise InstallerError (GetText ('noAddOnForThisVersion'))
                    downloadFolderPath = tempfile.mkdtemp (prefix = 'TapirInstaller_')
                    try:
                        downloadedFilePath = DownloadAsset (asset, downloadFolderPath, progressCallback)
                        self.SetRowStatus (row, GetText ('statusWaitingToInstall'), 'busy', 1.0)
                        with installLock:
                            self.SetRowStatus (row, GetText ('statusInstalling'), 'busy', 1.0)
                            if installMode == INSTALL_FOR_ME:
                                self.RunWithRetry (row, lambda : InstallAddOnForMe (row.installation, downloadedFilePath))
                            else:
                                InstallAddOn (row.installation.addOnsFolderPath, downloadedFilePath)
                    finally:
                        shutil.rmtree (downloadFolderPath, ignore_errors = True)
                    self.SetRowStatus (row, GetInstalledStatusTextOf (row.installation), 'success')
                except AllUsersTapirError as e:
                    self.SetRowStatus (row, GetText ('statusSkipped'), 'warning')
                    errorTexts[rowIndex] = GetText ('versionError', row.installation.version, e)
                except Exception as e:
                    self.SetRowStatus (row, GetText ('statusFailed'), 'error')
                    errorTexts[rowIndex] = GetText ('versionError', row.installation.version, e)

            threads = [threading.Thread (target = InstallRow, args = (rowIndex, row), daemon = True) for rowIndex, row in enumerate (selectedRows)]
            for thread in threads:
                thread.start ()
            for thread in threads:
                thread.join ()
            failures = [errorText for errorText in errorTexts if errorText is not None]
            succeededCount = len (selectedRows) - len (failures)
            if len (failures) == 0:
                resultText = GetText ('installedForAll', succeededCount)
            else:
                resultText = GetText ('installedForSome', succeededCount, len (selectedRows), '\n'.join (failures))
            self.RunOnUiThread (lambda : self.FinishWork (resultText, 'success' if len (failures) == 0 else 'error'))

        def UpdateInBackground (self, selectedRows):
            row = selectedRows[0]
            self.cancelEvent = threading.Event ()
            def progressCallback (downloadedSize, totalSize):
                if totalSize > 0:
                    self.SetRowStatus (row, GetText ('statusDownloadingPercent', int (downloadedSize * 100 / totalSize)), 'busy', downloadedSize / totalSize)
            def waitingCallback (isWaiting):
                self.RunOnUiThread (lambda : self.ShowWaitingForArchicad (isWaiting))
            canUpdateAgain = True
            try:
                with UpdateLock (row.installation, args.dryRun) as setWaitingForQuit:
                    self.SetRowStatus (row, GetText ('statusDownloading'), 'busy', 0.0)
                    resultText = UpdateAddOn (row.installation, self.releaseInfo, args.dryRun,
                        lambda statusText : self.SetRowStatus (row, statusText, 'busy', 1.0), progressCallback, self.cancelEvent, waitingCallback,
                        setWaitingForQuit)
                self.SetRowStatus (row, GetText ('statusDownloaded' if args.dryRun else 'statusUpdated'), 'success')
                kind = 'success'
            except InstallerWarning as e:
                resultText = str (e)
                self.SetRowStatus (row, GetText ('statusUpdated'), 'success')
                kind = 'warning'
            except UpdateCancelledError as e:
                resultText = str (e)
                self.SetRowStatus (row, GetText ('statusCancelled'), 'neutral')
                kind = 'neutral'
            except UpdateRunningError as e:
                # Nothing was touched, but the other update starts Archicad
                # again: updating from here would then quit that Archicad.
                resultText = str (e)
                self.SetRowStatus (row, GetText ('statusFailed'), 'error')
                kind = 'error'
                canUpdateAgain = False
            except Exception as e:
                resultText = str (e)
                self.SetRowStatus (row, GetText ('statusFailed'), 'error')
                kind = 'error'
            self.RunOnUiThread (lambda : self.FinishWork (resultText, kind, canUpdateAgain))

        def UninstallInBackground (self, selectedRows):
            errorTexts = []
            installMode = self.installMode
            for row in selectedRows:
                try:
                    if self.RunWithRetry (row, lambda : UninstallTapir (row.installation, installMode)):
                        self.SetRowStatus (row, GetText ('statusUninstalled'), 'neutral')
                    else:
                        self.SetRowStatus (row, GetText ('statusNotInstalled'), 'neutral')
                except Exception as e:
                    self.SetRowStatus (row, GetText ('statusFailed'), 'error')
                    errorTexts.append (GetText ('versionError', row.installation.version, e))
            if len (errorTexts) == 0:
                resultText = GetText ('uninstallFinished')
            else:
                resultText = GetText ('uninstallFailed', '\n'.join (errorTexts))
            self.RunOnUiThread (lambda : self.FinishWork (resultText, 'success' if len (errorTexts) == 0 else 'error'))

        def FinishWork (self, resultText, kind, canUpdateAgain = True):
            self.isWorking = False
            if isAutomatic:
                # Ends unseen, whatever happened: the Add-On sees at the next
                # start of Archicad whether it is the new version.
                self.destroy ()
                return
            if isUpdateMode and (not canUpdateAgain or kind in ['success', 'warning'] or self.rows[0].installation.archicadWasQuit):
                # Updating again would quit the Archicad that is starting,
                # without waiting for its process, which is not known here.
                # After a warning, Tapir is updated already.
                self.canUpdateAgain = False
            self.UpdateButtonStates ()
            self.ShowResult (resultText, kind)
            if self.wasMinimizedForWaiting and kind != 'success':
                # A minimized waiting installer shows what went wrong.
                self.deiconify ()
            if isUpdateMode and kind == 'success' and not args.dryRun:
                self.after (3000, self.destroy)

    app = InstallerApp ()
    app.mainloop ()
    return 0


def TryAttachWindowsConsole ():
    # The Windows executable is built with --windowed, so it has no console by
    # default. When run from a terminal with console flags, attach to the
    # parent console so print output becomes visible (best effort).
    if not IsUsingWindows () or (sys.stdout is not None and sys.stderr is not None):
        return
    try:
        import ctypes
        if ctypes.windll.kernel32.AttachConsole (-1):
            # In the console's code page, which the translated texts need.
            encoding = 'cp{0}'.format (ctypes.windll.kernel32.GetConsoleOutputCP ())
            try:
                codecs.lookup (encoding)
            except LookupError:
                encoding = None
            if sys.stdout is None:
                sys.stdout = open ('CONOUT$', 'w', encoding = encoding, errors = 'replace')
            if sys.stderr is None:
                sys.stderr = open ('CONOUT$', 'w', encoding = encoding, errors = 'replace')
    except Exception:
        pass


def ReplaceUnprintableCharacters ():
    # A translated text that the console or the file the output goes to
    # cannot encode (a Japanese text in a German console) is printed with
    # replacement characters instead of failing the installer.
    for stream in [sys.stdout, sys.stderr]:
        try:
            stream.reconfigure (errors = 'replace')
        except Exception:
            pass


def ApplyBetaVersions (args):
    # --betaVersions names the versions itself, so that an installer without it,
    # which ignores unknown options, does not replace the add-on with the latest
    # release instead: its update mode fails without --versions.
    if args.betaVersions is not None:
        args.versions = args.betaVersions


def Main ():
    # No abbreviations: a new option that starts like an existing one
    # would otherwise be read as that option, or make the parser exit.
    parser = argparse.ArgumentParser (description = INSTALLER_TITLE, allow_abbrev = False)
    parser.add_argument ('--console', dest = 'console', action = 'store_true', help = 'run in console mode without the GUI')
    parser.add_argument ('--versions', dest = 'versions', type = str, default = None, help = 'comma separated Archicad versions to install for (e.g. 28,29); default: all detected')
    parser.add_argument ('--betaVersions', dest = 'betaVersions', type = str, default = None, help = 'as --versions, but install the newest build, beta or release, instead of the latest release')
    parser.add_argument ('--addOnsFolder', dest = 'addOnsFolderPath', type = str, default = None, help = 'install into this Add-Ons folder instead of the detected ones (requires --versions with one version)')
    parser.add_argument ('--forMe', dest = 'forMe', action = 'store_true', help = 'install for the user who runs the installer, without administrator rights (the default)')
    parser.add_argument ('--allUsers', dest = 'allUsers', action = 'store_true', help = 'install for all users of this computer, into the Add-Ons folders (needs administrator rights)')
    parser.add_argument ('--uninstall', dest = 'uninstall', action = 'store_true', help = 'remove the installed Tapir Add-On instead of installing it')
    parser.add_argument ('--dryRun', dest = 'dryRun', action = 'store_true', help = 'detect and download only, do not modify the Add-Ons folders')
    parser.add_argument ('--reinstall', dest = 'reinstall', action = 'store_true', help = 'console mode: download and install the add-on also when the installed one is the latest release already')
    parser.add_argument ('--mockRoot', dest = 'mockRootPath', type = str, default = None, help = 'detect installations under this folder instead of the real system locations (for testing)')
    # The legacy update script (archicad-addon/Tools/update_addon_and_restart_archicad.py) detects update mode by this option string in this file at a release tag: keep the option name and this file's path.
    parser.add_argument ('--addOnFile', dest = 'addOnFilePath', type = str, default = None, help = 'update mode: replace this Tapir Add-On (.apx file or .bundle folder) with the latest release (requires --versions with one version)')
    parser.add_argument ('--archicadPort', dest = 'archicadPort', type = int, default = None, help = 'update mode: quit the Archicad listening on this port before replacing the add-on, and start it again afterwards')
    parser.add_argument ('--archicadPid', dest = 'archicadPid', type = int, default = None, help = 'update mode: also wait for this Archicad process to exit (requires --archicadPort)')
    parser.add_argument ('--waitForArchicadExit', dest = 'waitForArchicadExit', action = 'store_true', help = 'update mode: do not quit Archicad; replace the add-on once the --archicadPid process has exited, and do not start Archicad again')
    parser.add_argument ('--pendingMarker', dest = 'pendingMarkerPath', type = str, default = None, help = 'update mode: the marker file of the pending update (with --waitForArchicadExit); deleted when the update ended')
    parser.add_argument ('--automatic', dest = 'automatic', action = 'store_true', help = 'update mode: Tapir updates itself; show no window, ask for no administrator rights, and give up when the --pendingMarker file is deleted while waiting')
    parser.add_argument ('--finishUpdate', dest = 'finishUpdatePath', type = str, default = None, help = 'update mode: finish an update that waited for Archicad to close, from the request file the waiting installer wrote (run at the next login)')
    parser.add_argument ('--noRestart', dest = 'noRestart', action = 'store_true', help = 'update mode: do not start Archicad again after the update (for testing)')
    parser.add_argument ('--language', dest = 'language', type = str, default = None,
        help = 'the language of the texts: a code of archicad-addon/Sources/LOCALIZATION.md (e.g. INT, GER) or a language tag (e.g. de-DE); default: the language of the operating system')
    # Unknown options are ignored, so that a newer Add-On can pass new options
    # to an older installer: the windowed executable would exit silently.
    args, unknownArgs = parser.parse_known_args ()
    SetLanguage (GetRequestedLanguage (args.language))
    args.administratorDeclined = False
    ApplyBetaVersions (args)

    # The update that waited for Archicad to close, finished at the next
    # login: update mode for the add-on of the request, without an Archicad
    # to quit. The request is gone once it was used, so it runs only once.
    if args.finishUpdatePath is not None:
        request = ReadFinishUpdateRequest (args.finishUpdatePath)
        # Nothing to do (and nothing shown at login) when the add-on is gone
        # (uninstalled), or when an Archicad of its version runs already (the
        # system reopened it at login): the add-on is never replaced under a
        # running Archicad, and the Add-On offers the update again.
        if (request is None or not os.path.exists (request['addOnFile'])
                or IsArchicadVersionRunning (request['version'])):
            return 0
        finishArguments = GetFinishUpdateArguments (request, args.language)
        isConsole = args.console
        args = parser.parse_known_args (finishArguments)[0]
        ApplyBetaVersions (args)
        args.console = isConsole
        args.administratorDeclined = False
        # The administrator prompt below starts the installer with these.
        sys.argv = sys.argv[:1] + finishArguments

    # Update mode shows its progress in the GUI, although --versions would
    # otherwise mean console mode.
    isUpdateMode = IsUpdateMode (args)
    global IS_AUTOMATIC
    IS_AUTOMATIC = args.automatic and isUpdateMode
    # An update of an add-on that the user cannot replace (one in the Add-Ons
    # folder) needs administrator rights: the installer starts itself again
    # with the administrator prompt. When that fails, it goes on with the
    # user's rights and reports the error of the replace.
    if (isUpdateMode and IsUsingWindows () and not args.dryRun and args.addOnFilePath
            and not IsRunningAsAdministratorWin () and NeedsAdministratorToReplaceWin (args.addOnFilePath)):
        if IS_AUTOMATIC:
            # The Add-On does not start one here; its folder changed since.
            if args.pendingMarkerPath is not None:
                RemovePathQuietly (args.pendingMarkerPath)
            return 1
        try:
            StartAsAdministratorWin (sys.argv[1:])
            return 0
        except InstallerError:
            # A waiting update reports it at once (UpdateAddOn) instead of
            # failing when Archicad closes.
            args.administratorDeclined = True
    if args.console or (not isUpdateMode and (args.dryRun or args.uninstall or args.versions is not None or args.addOnsFolderPath is not None)):
        TryAttachWindowsConsole ()
        ReplaceUnprintableCharacters ()
        if len (unknownArgs) > 0:
            print (GetText ('ignoringUnknownOptions', ' '.join (unknownArgs)), file = sys.stderr)
        return RunConsoleInstaller (args)
    return RunGuiInstaller (args)


if __name__ == '__main__':
    sys.exit (Main ())
