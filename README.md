# Tapir: Archicad automation

[![Website](https://img.shields.io/badge/Website-archicad--api.com-blue)](https://archicad-api.com/)
[![Discord](https://img.shields.io/badge/Discord-join-blue?logo=discord&logoColor=fafafa)](https://discord.gg/NAnSennmpY)

**Website: [archicad-api.com](https://archicad-api.com/)** (command reference, scripts, coverage checklists and community)

Tapir adds hundreds of JSON commands to Graphisoft Archicad, on top of the official ones Graphisoft provides, so that the work you do by hand can be automated: reading and changing elements, properties, classifications, attributes, views, layouts, issues and more. You use them from Python scripts, from Grasshopper (Rhino) through the Tapir Grasshopper plugin, or without programming from the Tapir palette inside Archicad, which runs ready-made scripts with one click. Tapir is free and open source, made by ENZYME-APD and its community.

[![Archicad Add-On Build Check](https://github.com/ENZYME-APD/tapir-archicad-automation/actions/workflows/archicad_addon_build_check.yml/badge.svg)](https://github.com/ENZYME-APD/tapir-archicad-automation/actions/workflows/archicad_addon_build_check.yml)
[![Grasshopper Plugin Build Check](https://github.com/ENZYME-APD/tapir-archicad-automation/actions/workflows/grasshopper_plugin_build_check.yml/badge.svg)](https://github.com/ENZYME-APD/tapir-archicad-automation/actions/workflows/grasshopper_plugin_build_check.yml)
[![Tapir Installer Build Check](https://github.com/ENZYME-APD/tapir-archicad-automation/actions/workflows/installer_build_check.yml/badge.svg)](https://github.com/ENZYME-APD/tapir-archicad-automation/actions/workflows/installer_build_check.yml)
[![Archicad API coverage](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FENZYME-APD%2Ftapir-archicad-automation%2Fapi-coverage%2Fapi-coverage-badge.json)](https://archicad-api.com/api-coverage/)
[![Grasshopper coverage](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FENZYME-APD%2Ftapir-archicad-automation%2Fapi-coverage%2Fgh-coverage-badge.json)](https://archicad-api.com/gh-coverage/)
[![Field coverage](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FENZYME-APD%2Ftapir-archicad-automation%2Fapi-coverage%2Ffield-coverage-badge.json)](https://archicad-api.com/field-coverage/)

## Get started

### Install the Archicad Add-On

#### Easy installation (recommended)

Download and run the Tapir Installer. It detects the installed Archicad versions, downloads the matching Add-On version and installs it, so Archicad loads it automatically on the next start.

| Windows | macOS |
| --- | --- |
| [Download Installer](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirInstaller_Win.exe) | [Download Installer](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirInstaller_Mac.zip) |

Notes:
- **Windows:** "Install for me", the installer's default, needs no administrator rights; "Install for all users of this computer" copies the add-on into the Archicad folder under Program Files and asks for them. It is code signed through SignPath (see the [Code signing policy](#code-signing-policy)) unless the notes of a release say that its installer is unsigned; for an unsigned installer Windows SmartScreen may warn about an unknown publisher: click "More info", then "Run anyway".
- **macOS:** unzip the downloaded file and open the app (it is signed and notarized).

#### Manual installation

Download the latest version here:

<!-- archicad-versions:start (written by tools/devkits.py update) -->
| Archicad version | Windows | macOS |
| --- | --- | --- |
| Archicad 25 | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC25_Win.apx) | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC25_Mac.zip) |
| Archicad 26 | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC26_Win.apx) | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC26_Mac.zip) |
| Archicad 27 | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC27_Win.apx) | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC27_Mac.zip) |
| Archicad 28 | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC28_Win.apx) | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC28_Mac.zip) |
| Archicad 29 | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC29_Win.apx) | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC29_Mac.zip) |
| Archicad 30 | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC30_Win.apx) | [Download](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/TapirAddOn_AC30_Mac.zip) |
<!-- archicad-versions:end -->

Once you downloaded the Add-On files you have to install it in Archicad. Follow these steps to install the Add-On.

1. Place the downloaded file somewhere on your computer.
2. In Archicad run the command "Options > Add-On Manager".
3. Open the "Edit List of Available Add-Ons" tabpage, and click on the "Add" button.
4. Browse the downloaded Add-On file.
5. Click "OK" in the Add-On Manager.

#### Beta builds

To try a change before the weekly release, take a beta from the [Releases page](https://github.com/ENZYME-APD/tapir-archicad-automation/releases): a pre-release named like `3.1.1 beta 10962`, built automatically from the newest code for every Archicad version above. It has not been tested in Archicad as a whole, so don't use it for project work. *Tapir > About Tapir...* shows which build is running.

To get betas from Tapir itself, open *Tapir > Settings...* and set *Versions*, under *Updates*, to *Beta*. The online check and *Check for Updates...* then offer the newest build, beta or release, and with *Tapir > Update Tapir Automatically* ticked it is installed when you close Archicad. Back on *Stable*, Tapir keeps the beta you have until a newer release is out, also the release of the beta's own version. To go back at once, put the add-on file of the [latest release](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest) in its place. You can also install a beta's file by hand, as described above.

#### Installing for a whole office

For IT staff who install Tapir on many computers or keep it current with a script or a deployment tool (Intune, Jamf, a login script):

- **Run the installer without its window.** Name only the Archicad versions your office uses; without `--versions` it installs for every Archicad it finds. Archicad must be closed. The installer ends with exit code 0 when everything was installed, and with another code when an Archicad version could not be.
  - Windows, as administrator or from your deployment tool: `TapirInstaller_Win.exe --console --allUsers --versions 28,29`
  - macOS, as root (`sudo`, or your deployment tool), after unzipping `TapirInstaller_Mac.zip`: `TapirInstaller.app/Contents/MacOS/TapirInstaller --console --allUsers --versions 28,29`
  - `--allUsers` puts the Add-On into the Add-Ons folder of each Archicad installation, for every user of the computer. `--addOnsFolder <path> --versions 29` installs into the one Add-Ons folder you name instead. `--uninstall` removes Tapir again. The [installer's README](archicad-addon/Installer/README.md#running-from-source) lists every option.
- **Download only when there is a new release.** The installers of releases after 2.2.0 download nothing for an Archicad whose Tapir is the newest release already (`--reinstall` installs it again anyway). Earlier installers download the Add-On every time they run, also with `--dryRun`. Downloading the installer itself counts too, so before running it on a schedule, ask GitHub for the newest release's version and fetch and run the installer only when it changed:
  - `https://api.github.com/repos/ENZYME-APD/tapir-archicad-automation/releases/latest` answers with JSON whose `tag_name` is the newest version (for example `2.2.0`). Keep the one you installed and compare.
  - A new release comes out at most once a week, on Mondays, so checking once a day is plenty.
  - Never download the installer or the Add-On files on a timer to see whether they changed: they change only with a release, and every fetch is counted as a download of Tapir.
- **Or use the ready-made scripts**, which do both: [`tapir-office-update.ps1`](docs/downloads/office/tapir-office-update.ps1) for Windows and [`tapir-office-update.sh`](docs/downloads/office/tapir-office-update.sh) for macOS (also on the website: `https://archicad-api.com/downloads/office/`). They download the installer only when a new release is out, remember the release they installed, wait while Archicad is open and try a failed install again the next day at the earliest, so they may run as often as you like. They download a copy of the installer that only they use (`TapirInstaller_Win_office.exe`, `TapirInstaller_Mac_office.zip`), so the [Downloads page](https://archicad-api.com/downloads/) counts the installs they make apart from the others.
  - Windows, as administrator: `powershell -ExecutionPolicy Bypass -File tapir-office-update.ps1 -Versions 28,29`
  - macOS, as root: `sudo bash tapir-office-update.sh --versions 28,29`
- **Fetch only what you install.** A computer needs only the Add-On files of its own Archicad versions. To copy the files yourself, take `TapirAddOn_AC<version>_Win.apx` or `TapirAddOn_AC<version>_Mac.zip` of the release once, keep them on your server and install them from there (see [Manual installation](#manual-installation)).
- **Updates by users.** The Add-On looks for a new release once a day. An Add-On in the user's own folder then updates itself when Archicad closes, unless *Tapir > Update Tapir Automatically* is turned off; one installed for all users only offers the update. Users can also update from *Tapir > Check for Updates...*. With `"onlineChecks": "onRequest"` in a user's `Documents/Tapir/config.json` (or *Online checks* in *Tapir > Settings...* in Archicad) it looks only when the user asks, so your deployment decides when the office updates.

### Install the Grasshopper plugin

You can install the plugin from the Rhino Package Manager. The package is called "tapir".

### Run a command from Python

With Archicad and the Tapir Add-On running, this script asks the Add-On for its version. It needs nothing but Python. Archicad listens on port 19723; when several Archicads run, the others use the next ports (19724, 19725, ...).

```python
import json
import urllib.request

request = urllib.request.Request("http://127.0.0.1:19723", headers={"Content-Type": "application/json"})
body = {
    "command": "API.ExecuteAddOnCommand",
    "parameters": {
        "addOnCommandId": {"commandNamespace": "TapirCommand", "commandName": "GetAddOnVersion"},
        "addOnCommandParameters": {},
    },
}
with urllib.request.urlopen(request, json.dumps(body).encode()) as response:
    print(json.load(response)["result"]["addOnCommandResponse"])  # {'version': '...'}
```

Every Tapir command is called this way: change `commandName` and put the command's parameters in `addOnCommandParameters`. The [examples](archicad-addon/Examples/) use `aclib`, a small helper that does this for you.

#### The official Python client: multiconn_archicad

For anything bigger than a short script, use [multiconn_archicad](https://szamosimate.github.io/multiconn_archicad/), Tapir's official Python client (`uv add multiconn_archicad` or `pip install multiconn_archicad`, Python 3.12 or later). It has a method for every Tapir command and every official Archicad command, checks the parameters before it sends them and returns typed answers. The [Tapir MCP server](https://archicad-api.com/ai/) is built on it. Start with its [getting started page](https://szamosimate.github.io/multiconn_archicad/getting-started/quickstart/), which works with one open project:

```python
from multiconn_archicad import UnifiedApi
from multiconn_archicad.models.official.types import ElementType

api = UnifiedApi()  # the palette's Archicad when run from the Tapir palette, else the first one found
print(api.tapir.application.get_add_on_version())
walls = api.official.element_listing.get_elements_by_type(ElementType.WALL)
print(f"Walls found: {len(walls)}")
```

To run a script like it from the Tapir palette, follow the [first Python script tutorial](https://archicad-api.com/tutorials/first-python-script/). When a tool needs several projects or Archicads at once, its [documentation](https://szamosimate.github.io/multiconn_archicad/) shows how to add connection management.

#### Preview a change with `dryRun`

The commands that delete or change can be asked what they would do first. With `"dryRun": true` among its parameters such a command makes all the checks of a real run, with the same errors, but changes nothing in the project and adds no undo step; its response is a real run's plus `"dryRun": true`, and says for each target what would happen (`"wouldDelete": true` for an element `DeleteElements` would delete; for the bulk setters `SetPropertyValuesOfElements`, `SetClassificationsOfElements`, `SetCategoryValuesOfElements` and `SetGDLParametersOfElements`, `"wouldChange"` with the target's `oldValue` and the `newValue` a real run would write). Without `dryRun`, or with `false`, the command works as before. The [command reference](https://archicad-api.com/archicad-addon/) says which commands take it.

```python
preview = aclib.RunTapirCommand('DeleteElements', {'elements': elements, 'dryRun': True})
if all(result['success'] for result in preview['executionResults']):
    aclib.RunTapirCommand('DeleteElements', {'elements': elements})
```

### Use the Tapir palette in Archicad

The Add-On adds a **Tapir** menu to Archicad; open the palette with **Tapir > Tapir Palette**.

- The palette lists the scripts of [builtin-scripts/](builtin-scripts/), which it reads from this repository on GitHub when Archicad starts, the scripts of the GitHub repositories and folders named in its configuration file (`Documents/Tapir/config.json`), and the scripts you add with its *Add* button.
- Choose a script and run it. Python scripts run with [uv](https://docs.astral.sh/uv/), which takes care of Python and of the packages the script needs; if uv is missing, the palette offers to install it. The script is told the port of the Archicad it was started from, so it works on that Archicad, and its output is shown in the palette. A running script can be stopped.
- *Tapir > Manage Script Shortcuts...* puts up to six scripts on the menu commands *Tapir > Run Script Shortcut 1* to *6*, which you can give keyboard shortcuts in Archicad's Work Environment. The Script Manager does it too: the *Shortcut* pop-up and *Menu name* of the selected script, and the *Shortcut* column of its list shows which script is on which slot.

### Update the Add-On

- **Automatically (the default):** when an online check finds a newer release, Tapir downloads it in the background and installs it when you close Archicad, without asking; the next start loads the new version. *Tapir > Update Tapir Automatically* turns this off (`autoUpdateAddOn` in `Documents/Tapir/config.json`). Tapir offers the update instead, as described below, when it is installed for all users of the computer, in a folder that only an administrator can change. It never updates itself while *Online checks* is *Only when I ask*.
- **From Archicad:** *Tapir > Check for Updates...*, or the *Check for Updates* button at the right end of the Tapir palette, next to the installed version. When an online check finds a newer release, *Tapir > Settings...* can also ask you about it: under *When a Tapir update is found*, *Ask when Archicad starts* asks once, as soon as the start's online check found it (`askUpdatingAddOnAtStart` in `Documents/Tapir/config.json`), and *Ask before each script runs* asks before a palette script runs (`askUpdatingAddOnBeforeEachExecution`); both are off by default and unavailable while *Online checks* is *Only when I ask*. If a customised Work Environment hides *Settings...* from the Tapir menu, add it back in *Options > Work Environment*. When a newer release exists for your Archicad version, the menu command reads *Update Tapir to &lt;version&gt;...* and the button *Update to &lt;version&gt;*. Archicad loads Add-Ons only when it starts and cannot reload one while it runs, so the new Add-On needs a restart either way. You choose when:
  - **Update when Archicad closes** (the default): the Tapir Installer is downloaded now and waits, and Archicad keeps running, so your work is not interrupted. When you close Archicad, the installer replaces the Add-On; Archicad is not started again, and the next start loads the new version. The installer's window is minimized while it waits, and closing it asks before it cancels the update. Until then the palette's Run button tooltip says that the update is ready, and the menu command and the button tell so instead of offering the update again. Every Archicad that uses the same Add-On file waits for it, so the update happens when the last of them closes. If you shut the computer down or log off with Archicad open, the update is finished when you next log in. On Windows, an Add-On in a folder that only an administrator can change asks for administrator rights when you choose the update, not when Archicad closes; if you decline, nothing is left pending.
  - **Update and Restart Archicad**: the Tapir Installer quits Archicad, replaces the Add-On and starts Archicad again.

  Scripts, including the marketplace scripts, are not part of the Add-On and need no restart.
- **Without that menu command or button:** older Tapir releases have neither. Download and run the [Tapir Installer](#easy-installation-recommended) with Archicad closed: it replaces the Add-On in every Archicad version you select. Later updates can then be made from Archicad.

## What you can do

- **[Command reference](https://archicad-api.com/archicad-addon/):** every Tapir command with its parameters, its response and a Python example from [archicad-addon/Examples](archicad-addon/Examples/).
- **The palette's built-in scripts**, in [builtin-scripts/](builtin-scripts/):
  - [AutomaticNumberingBasedOnPolyline](builtin-scripts/AutomaticNumberingBasedOnPolyline.py): sets the Element IDs of the selected elements in the order they follow along a selected polyline.
  - [BatchPublisher](builtin-scripts/BatchPublisher.py): publishes the chosen Publisher Sets in one go, now or on a schedule, optionally after receiving the Teamwork changes and updating the drawings on the layouts.
  - [ComplexElementFinder](builtin-scripts/ComplexElementFinder.py): finds the elements that make the project heavy (outlines with too many points, 3D models with too many polygons), selects them, and can reduce the points of polylines, fills and slabs.
  - [OrthoWallFinder](builtin-scripts/OrthoWallFinder.py): finds the walls that are not aligned to a 90° or 45° angle grid, highlights and selects them.
  - [ProjectHealthCheck](builtin-scripts/ProjectHealthCheck.py): runs quality checks on the model (elements without an Element ID, zones with the same number, unclassified or duplicate elements, unused stories and layers, ...); the findings can be selected, exported to Excel or CSV, or turned into Issues.
  - [PropertyHighlighter](builtin-scripts/PropertyHighlighter.py): colors the elements by the value of a chosen property, with a legend of the values.
  - [SolidOperationExplorer](builtin-scripts/SolidOperationExplorer.py): lists the solid element operations, highlights their targets and operators, and finds and removes the ones that no longer have an effect.
  - [UnusedViewCleaner](builtin-scripts/UnusedViewCleaner.py): finds the views of the View Map that are neither placed on a layout nor published, and moves the chosen ones into a separate folder.
- **[Your own palette scripts](builtin-scripts/README.md):** how to write a script for the palette, test it and share it in the [script marketplace](marketplace/README.md), with a [template](builtin-scripts/template/TEMPLATE.py) to start from.
- **[Workflows](archicad-addon/Workflows/):** Python scripts that combine several commands into a task, such as auditing library parts, syncing attributes between two Archicads or exporting the 3D model to OBJ.
- **[Grasshopper plugin](grasshopper-plugin/):** the commands as Grasshopper components, for visual scripting in Rhino. This is work in progress.
- **[How Tapir works](https://archicad-api.com/dev/):** for developers: how the pieces connect, where the code of each lives, how to build the add-on and what a pull request goes through.
- **[Tapir GitHub wiki](https://github.com/ENZYME-APD/tapir-archicad-automation/wiki):** developer documentation.

## Ask for something

A job you do by hand in Archicad that Tapir could do for you, or something that does not work? [Open an issue](https://github.com/ENZYME-APD/tapir-archicad-automation/issues/new/choose), or write it in the bug report or feature request channels of the [Discord server](https://discord.gg/NAnSennmpY), from where it becomes an issue. Name the job and how you do it now. The project's issue bot answers it and, when it can, opens a pull request that does it.

The Add-On of every such pull request is built for every Archicad version, and a comment on the pull request links the downloads. Anyone can try it: load it through *Options > Add-On Manager* and say on the pull request whether it works for you. Testers can check pull requests on their own Archicad with the [community test runner](tools/community-test-runner/).

## Coverage

### Archicad API coverage

How much of the Archicad API the Tapir Add-On already uses. The image is updated automatically several times a day; the [full checklist](https://archicad-api.com/api-coverage/) lists every function. To ask for one, file an "Archicad API request" issue that names it.

<a href="https://archicad-api.com/api-coverage/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/api-coverage-dark.svg">
    <img alt="Archicad API coverage of Tapir" src="https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/api-coverage.svg">
  </picture>
</a>

### Grasshopper coverage

How many of the Tapir Add-On's commands the Grasshopper plugin's components call, and whether they cover each command's parameters, updated the same way; the [full checklist](https://archicad-api.com/gh-coverage/) lists every command with its components and the parameters they miss.

<a href="https://archicad-api.com/gh-coverage/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/gh-coverage-dark.svg">
    <img alt="Grasshopper coverage of the Tapir commands" src="https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/gh-coverage.svg">
  </picture>
</a>

### Field coverage

How many of the settings of Archicad's element types (every field of each element struct) a Tapir command can set by
name, updated the same way; the [full list](https://archicad-api.com/field-coverage/) shows every element type and
field. On Archicad 29 and 30, `GetElementFields` and `SetElementFields` reach every field by its path, also the ones
without a key of their own.

<a href="https://archicad-api.com/field-coverage/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/field-coverage-dark.svg">
    <img alt="Archicad element fields in Tapir" src="https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/field-coverage.svg">
  </picture>
</a>

## Overview

The diagram below explains the components and their dependencies.

![Tapir](branding/diagrams/TapirArchitecture.png?raw=true)

## Roadmap

[The Tapir Roadmap](https://github.com/orgs/ENZYME-APD/projects/4/views/1) is the older planning board; current work is in the [issues](https://github.com/ENZYME-APD/tapir-archicad-automation/issues) and [pull requests](https://github.com/ENZYME-APD/tapir-archicad-automation/pulls).

## Contributing

Tapir is developed in this repository: the Add-On, the Grasshopper plugin, the
installer, the marketplace scripts and the docs. [How Tapir works](https://archicad-api.com/dev/) maps
the code, and [CONTRIBUTING.md](CONTRIBUTING.md) has how to build it, how to run the tests, how to add a command and what a pull request needs. Testing a pull request's
build on your Archicad is a contribution on its own — the
[community test runner](tools/community-test-runner/) does the work. Please report security problems
privately, as [SECURITY.md](SECURITY.md) describes, not in an issue.

## Code signing policy

Free code signing provided by [SignPath.io](https://about.signpath.io), certificate by [SignPath Foundation](https://signpath.org).

This covers the Windows installer, `TapirInstaller_Win.exe`. It is built from this repository's sources by GitHub Actions on GitHub-hosted runners, and it is signed only after a manual approval. When a release cannot be signed, its Windows installer is released unsigned and its release notes say so. The Windows Add-On files (`.apx`) are not code signed. The macOS installer and macOS Add-Ons are signed and notarized with the project's own Apple Developer ID.

Team roles:
- Committers and reviewers: the maintainers with write access to this repository. Pull requests from people without write access, and the draft pull requests the project's automation opens from issues, are reviewed by a committer before they are merged; they are never merged automatically. Changes to the installer and to the build and release definitions are never merged automatically either, whoever proposes them.
- Approvers: [Tibor Lorántfy](https://github.com/tlorantfy)

### Privacy

The Tapir Installer contacts only GitHub:
- When its window opens, it asks `api.github.com` (or, if that fails, `github.com`) for the latest Tapir release.
- It downloads the Tapir Add-On from GitHub's release download servers when you click Install, or automatically when the Tapir Add-On's own update started it after you confirmed the update in Archicad.

These are plain HTTPS requests. Like any web request they show your IP address and the installer's name to GitHub, where the [GitHub General Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement) applies. The installer sends no personal data, has no telemetry and uploads nothing. During an update it also talks to the Archicad running on your own computer (127.0.0.1) to quit and restart it, which the Add-On announces before the update; this does not leave your computer. An update installed when Archicad closes does not talk to Archicad; it waits for the Archicad process to exit and then deletes the Add-On's marker of the pending update (`TapirPendingUpdate_<hash>.txt` in your temp folder, which holds the process ids of the installer and of the Archicads it waits for). While it waits, it registers itself to finish the update at your next login, in case the computer is shut down first: on Windows a `RunOnce` entry of your user account, on macOS a LaunchAgent in `~/Library/LaunchAgents` written when a logout ends the installer; each runs once and removes itself, and the request file next to the marker is deleted when it is used. The installer writes only into the Add-Ons folders of the Archicad installations you select, or during an update next to the Tapir Add-On being updated, plus temporary files in your temp folder (an update lock file, `TapirUpdate_<port>.lock`, stays there). It can remove the Add-On again (Uninstall button, or `--uninstall`). Apart from this, this program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

The Tapir Add-On's Script Manager reads the list of [marketplace scripts](https://archicad-api.com/scripts/) from GitHub (`raw.githubusercontent.com`). A script you install or update, and the README and screenshots it shows for one, come from jsDelivr's CDN (`cdn.jsdelivr.net`), which serves the files of this repository; the helpers a script may need come from GitHub. When one of the two hosts cannot be reached (some networks block jsDelivr), the Script Manager reads the same file from the other: a script from GitHub, the list or the helpers from jsDelivr; a script's code is checked against its SHA-256 from the list whichever host it came from. Like any web request, these show your IP address to jsDelivr (and the networks that deliver its files) or to GitHub, where the [jsDelivr privacy policy](https://www.jsdelivr.com/terms/privacy-policy-jsdelivr-net) or GitHub's applies. Tapir sends nothing else with them. The Scripts page's download counts come from jsDelivr's public statistics: one total per file and day, read by this repository's site-data workflow. Tapir never receives or keeps who downloaded a script.
