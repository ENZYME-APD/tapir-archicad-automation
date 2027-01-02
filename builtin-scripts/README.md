# Tapir palette scripts

The Tapir Palette in Archicad (*Tapir Palette* in the Tapir menu) runs Python scripts that drive
Archicad through the Tapir and official JSON commands. The scripts in this folder are the built-in
ones: every Tapir user has them in the palette. This page explains how such a script is written,
how to try your own, and how to share it.

## Where the palette gets its scripts

The palette reads `Documents/Tapir/config.json`, which it creates with the defaults when it does
not exist yet. Its list of scripts is built when Archicad starts and again when you choose
*Reload scripts...* at the bottom of the palette's script list, from:

- **`repositories`:** GitHub repositories. The default entry is this folder:

  ```json
  {
      "displayName": "Tapir",
      "repoOwner": "ENZYME-APD",
      "repoName": "tapir-archicad-automation",
      "relativeLoc": "builtin-scripts"
  }
  ```

  This entry is not downloaded: the add-on carries the files of this folder, packed into it when it
  is built, and writes them out to a temporary folder, keeping their paths, so a script finds the
  files next to it. They are written only when the files there are not the add-on's (the first
  start, after a Tapir update, or when the system emptied its temporary folder), and Tapir asks
  GitHub nothing for them. So the built-in scripts are the ones of your Tapir release, which use the
  commands it has, and a script changed here reaches you with the next Tapir update. Remove the
  entry to hide them. To keep one script as it is when Tapir is updated, tick *Keep this version*
  for it in the Script Manager: a copy is installed like a marketplace script and listed in its
  place (#3047); *Use Tapir's version* goes back to the built-in one.

  Every file below `relativeLoc` of any other repository, in its default branch, is downloaded into
  the same temporary folder, keeping its path. The download runs in the background, so Archicad
  never waits for GitHub: the palette first lists the files downloaded the last time, and lists them
  again once the new download is done. Only what changed is downloaded: one request asks GitHub
  whether the folder changed since the last download, and when it did, only the changed subfolders
  are listed and only the new and changed files downloaded (a file deleted from the temporary folder
  is downloaded again). A repository that cannot be reached keeps its earlier files. The scripts are
  listed as `<file name> (<displayName>)`, or `<file name> (<repoOwner>/<repoName>)` without a
  `displayName`.
- **`localFolders`:** folders on your computer or a network drive (`displayName`, `path`). The
  scripts run from where they are; nothing is copied.

  The Script Manager's *Add scripts...* button adds either for you (*A folder of scripts...*,
  *A GitHub repository...*), keeping every other key of `config.json`; right-click the folder or
  repository in its *Installed* tab to take it out of the list again (nothing is deleted).

  *Tapir > Settings...* lists them too, under *Script sources*, with Tapir's built-in scripts and
  *Personal* first: *Add folder...* and *Add GitHub repository...* add one, *Remove* takes one
  out of the list, and *Rename...* (or a double click) changes the name the palette and the Script
  Manager show for it, written as its `displayName` (left out when it is back to its default name).
  The built-in scripts and *Personal* are renamed with the optional top-level keys
  `builtInScriptsDisplayName` and `myScriptsDisplayName`. A name is only shown: favourites,
  shortcuts and hidden scripts are kept by the script's file, so renaming a source keeps them.

  The Script Manager's *Source* column, its source filters and the palette's headings sort every
  script into one of four families: *Built-in* (the scripts that come with Tapir, also a kept copy
  of one), *Marketplace* (installed from a marketplace catalogue, with its version), *Office* (the
  `folder` sources of the office policy, shown by the source's `name`) and *Personal* (everything
  you add: the `custom-scripts` folder and its subfolders, *Add scripts...*, and the folders and
  repositories of `config.json`, also a server folder added to `localFolders` by hand). Where
  exactly a script is (its folder, subfolder or repository) is in its details, and the source
  filters list a family's places under it when it has more than one. A subfolder of
  `custom-scripts` named like a family is not a place of its own.
- The `Documents/Tapir/custom-scripts` folder and the scripts added with the Script Manager's
  *Add scripts... > A script file...* (or dropped on its list). *New script...* writes a new
  script there, the website's first tutorial script, and opens it in your editor. To organize your scripts, put them in subfolders of `custom-scripts`:
  the `.py` files directly in each subfolder are listed after the folder's own files, under a
  bold heading with the subfolder's name, by folder and file name. Only one level is read, and
  folders whose name starts with `.` or `_` and `utilities` folders (helper modules) are skipped.
  *Add scripts... > Open the personal scripts folder* in the Script Manager opens `custom-scripts` in
  Explorer or the Finder (and creates it when it is missing); scripts put there are listed after
  *Reload scripts...*. A file deleted in the Script Manager goes to `Documents/Tapir/removed-scripts`,
  and *Undo* puts it back until Archicad is started again.

By default only the `.py` files directly in `relativeLoc` (or the local folder) are listed; files in
subfolders, like `utilities/` here, are downloaded (here: written out) but not listed. That is how helper modules and
[template/TEMPLATE.py](template/TEMPLATE.py) stay out of the list. A repository or local folder can
change this with patterns, which are regular expressions that must match the whole path:

| Key | Matched against | Effect |
| --- | --- | --- |
| `excludePattern` | The path in the repository, including `relativeLoc` (`builtin-scripts/Foo.py`); in a local folder, the path relative to the folder (`Foo.py`) | Every file that does not match is listed, `.py` or not, in subfolders too |
| `includePattern` | The same | Only the matching files are listed; ignored when `excludePattern` is set |
| `excludeFromDownloadPattern` (repositories only) | `<repoOwner>/<repoName>/<path in the repository>` | The matching files are not downloaded (for the built-in scripts: not written out) |

A wildcard is not a regular expression: for all `.py` files write `.*[.]py` (or `.*\\.py` in the JSON file), not
`*.py`. A pattern that is not a regular expression is ignored, as if the key were missing, and the Report window
says so each time the scripts are listed.

A repository entry can also have a `token` (a GitHub token for a private repository; it is sent to
GitHub and passed to the scripts as `--token`), and both kinds of entry a `uvProject` (the folder of
a `pyproject.toml`, relative to `relativeLoc` or the local folder) to run the scripts in that uv
project instead of as standalone scripts.

The tooltip of the script list and of the *Run Script* button shows the selected script's summary
and what it changes, both read from the script itself (see [Writing a script](#writing-a-script)).

## When Tapir goes online

Tapir goes online by itself for two things only: it looks up the latest Tapir release (for the
update button and *Check for Updates...*), and it downloads the repositories you added to
`repositories` and, when you installed a marketplace script, the marketplace's list of scripts (to
mark the scripts that have an update). Both run in the background; Archicad never waits for them.
The built-in scripts are never downloaded. When it does that is the `onlineChecks` key of
`config.json`, which *Online checks* in *Tapir > Settings...* also sets (*At every Archicad start*,
*Once a day*, *Only when I ask*):

| `onlineChecks` | Tapir goes online by itself |
| --- | --- |
| `"everyStart"` | at every Archicad start |
| `"daily"` (the default, also when the key is missing) | at the first start of a day: when it last did so successfully 20 hours ago or more |
| `"onRequest"` | never |

At a start that does not go online, the palette lists the files downloaded the last time, and the
update button shows what the last lookup in that Archicad version found (each Archicad version looks
for its own add-on file, so each keeps its own result). What you ask for always goes online, whatever the
setting: *Check for Updates...*, *Reload scripts...*, and opening the Script Manager. When each last
succeeded is kept in `Documents/Tapir/online-checks.json`; delete it to make the next start go online.

When an online check finds a newer Tapir, the update button and the *Update Tapir to ...* menu item
say so, and nothing is installed until you choose it. If you want Tapir to update itself, tick *Update
Tapir Automatically* in the Tapir menu (`autoUpdateAddOn` in `config.json`, off by default): it then
downloads the update in the background and installs it when you close Archicad, without asking. Even
then it does not update itself when it is in a folder that only an administrator can change (installed
for all users of the computer), with *Only when I ask*, or when the office policy leaves updates to the
office. Under *When a Tapir update is found* in *Tapir > Settings...*, Tapir can also ask you: *Ask
when Archicad starts* (`askUpdatingAddOnAtStart`) once the start's online check found it, and *Ask
before each script runs* (`askUpdatingAddOnBeforeEachExecution`). Both are off by default and
unavailable with *Only when I ask*. With a customised Work Environment, *Settings...* may be missing
from the Tapir menu: add it in *Options > Work Environment*.

## How a script runs

The palette runs a `.py` file with [uv](https://docs.astral.sh/uv/):

```
uv run --script <script>.py --port <port of this Archicad>
```

uv reads the script's dependencies and Python version from its inline metadata, makes an
environment for it and runs it. `aclib` reads `--port` (and `--host`) from the command line, so the
script talks to the Archicad whose palette started it, even when several are running. The palette
reports what the script prints and its exit code.

## Writing a script

Start from [template/TEMPLATE.py](template/TEMPLATE.py): copy it into this folder (or your own,
see [Testing your script](#testing-your-script)), rename it and change it. A built-in script has
these parts, in this order:

1. **The `# /// script` header** that uv reads:

   ```python
   # /// script
   # requires-python = ">=3.11"
   # dependencies = []
   # ///
   ```

   The built-in scripts use the standard library only (`dependencies = []`), so they start quickly
   and work offline; the window is made with `tkinter`.
2. **The `# /// tapir` header**, Tapir's own, which uv ignores:

   ```python
   # /// tapir
   # category = "element-data-properties"
   # archicad-versions = [25, 26, 27, 28, 29, 30]
   # min-tapir-version = "1.5.7"
   # changes = "read-only"
   # ///
   ```

   `changes` says what running the script can change: `model` (anything in the project), `files`
   (it only writes files) or `read-only` (nothing). The palette shows it as *Changes the model*,
   *Writes files* or *Read only*; when in doubt, write `model`. `category` is one of the
   [marketplace's categories](../marketplace/README.md#categories); the palette groups the scripts
   by it, and a script without one is listed under *Other*. A built-in script needs `changes` and
   `category` (the category of its marketplace copy, when it has one). A
   [marketplace](#sharing-your-script) script also needs `archicad-versions` (the
   Archicad versions it works in) and `min-tapir-version` (the newest of the versions the
   [command reference](https://archicad-api.com/archicad-addon/) shows
   for the Tapir commands it uses). [marketplace/README.md](../marketplace/README.md#the-scripts-headers)
   defines these keys.
3. **A docstring** with the script's name alone on its first line, a blank line, then one paragraph
   on what the script does. The palette shows that paragraph as the script's summary. Credits (`by
   <author>`, a link, a "Modified by" line) and more details go in later paragraphs.
4. **`SCRIPT_NAME`**, the name shown in the window's title and in its error messages.
5. **The window**, made with [utilities/ui.py](utilities/ui.py):
   - `ScriptWindow(title, description)`: a header with the name and the description, a `body`
     frame for your widgets, and a footer with a status line, a *Keep on top* switch and the
     buttons. `add_button(text, action, primary=False)` adds a button, `set_status(text, kind)`
     writes the status line (`kind` is `info`, `ok`, `warning` or `error`), `with busy(text):`
     disables the buttons while a long call runs, `guarded(action)` shows an error in the status
     line instead of closing the window (buttons are guarded already), `ask_ok_cancel(title,
     message)` asks before a change, and `run(on_start=..., on_close=..., can_close=...)` shows the
     window.
   - `make_tree(parent, columns)`: a list with a scrollbar; `columns` holds
     `(id, heading, width, anchor)` tuples. Place it with `tree.container.grid(...)`.
   - `require_archicad(SCRIPT_NAME)`: call it first; it stops with a clear message when no
     Archicad answers.
6. **The Archicad calls**, through [utilities/archicad.py](utilities/archicad.py). These raise
   `ArchicadError`, which the window shows in its status line:
   - `run_tapir(command, parameters)` runs a [Tapir command](https://archicad-api.com/archicad-addon/),
     `run_command(command, parameters)` an official one (`API.` is added when missing).
   - `get_details_of_elements(elements, fields)`, `get_elements(scope, element_types, filters)`
     (`scope` is `selection`, `story` or `project`), `get_story_names()`,
     `select_elements(element_ids)`, `item_errors(items)` and `batched(items)`.
   - `show_progress(text, done, total)` shows the script's progress in the Tapir Palette (a ring over the Run
     button, the text in place of the script list, a red Stop button) and returns `True` once the user clicked
     Stop, so a loop can end at a safe point; `end_progress()` gives the palette its buttons back. With an older
     Tapir or the palette closed it shows nothing and returns `False`, without printing anything.

   To save a table, [utilities/export.py](utilities/export.py) has `write_table(path, headers,
   rows)`, which writes an Excel workbook for an `.xlsx` path and a CSV file otherwise, and
   `FILE_TYPES` for the save dialog.
7. **`if __name__ == "__main__":`**, which calls `require_archicad(SCRIPT_NAME)` and opens the
   window.
8. **Other languages** (optional, #4694): write the window's texts in English with `_("...")` of
   [utilities/language.py](utilities/language.py) and give each language with
   `add_translations("FRA", {"English text": "texte français", ...})`; the script then speaks the
   language of Tapir > Settings > Language, which the palette passes in `TAPIR_LANGUAGE`, and English
   for any text without a translation. The palette's title and summary in that language are
   `title.FRA` and `summary.FRA` in the `# /// tapir` block. The format is in
   [marketplace/README.md](../marketplace/README.md#translations).

The script imports `utilities` and `aclib` from the folder it is in, so it must stay next to the
`utilities/` and `aclib/` folders.

### A README for a script on disk

The Script Manager's *Installed* tab shows a formatted README for a script in `custom-scripts`, in a
folder of `localFolders` or added with *Add scripts...*, as it does for a marketplace script: put
`<script name>.md` next to `<script name>.py` in the same folder (`Numbering.md` next to
`Numbering.py`). Without one it shows the script's docstring. It is written in Markdown, as a
marketplace README: headings, lists, tables and code are formatted, a link shows its text only, and
the text is never shown as HTML. Its first `#` heading is left out, as the script's name is shown
above it.

Images are written in the text, with a path relative to the README, and are shown where they are
written: `![The numbered doors](images/numbering-1.png)`. PNG, JPG, GIF, WebP, BMP and SVG files can
be shown, with no limit on their number or size, scaled to the width of the details. The images of
several scripts can share one folder, such as `images/`; a folder without a `.py` file is not listed
in the palette. The README and its images are read when the script is selected, so a README edited
on a shared folder shows the next time the script is selected; when the folder cannot be reached,
the details say so and show the docstring.

## Testing your script

Add a local folder to `localFolders` in `Documents/Tapir/config.json`, keeping the existing
entries:

```json
"localFolders": [
    {
        "displayName": "My scripts",
        "path": "C:\\Users\\me\\tapir-archicad-automation\\builtin-scripts"
    }
]
```

On macOS the path looks like `/Users/me/tapir-archicad-automation/builtin-scripts`. The easiest
folder is this one in your clone of the repository; any other folder needs copies of `utilities/`
and `aclib/` next to the script. Then choose *Reload scripts...* in the palette: your script appears
as `<file name> (My scripts)`. Edits to the file take effect the next time you run it.

## Sharing your script

Scripts made by Tapir users are shared in this repository's [script marketplace](../marketplace/README.md):
one folder per script, `marketplace/<slug>/`, with the script, a `listing.json` and a `README.md`.
They are not built-in scripts: nobody gets one without choosing to install it. The website's
[Share a script](https://archicad-api.com/scripts/share/) page explains it for users.

There are three ways to send a script:

- **On Discord:** post it in the `#share-a-script` channel of the
  [Tapir Discord server](https://discord.gg/NAnSennmpY), with a few words on what it does and which
  Archicad version you use. No GitHub account is needed.
- **From the Tapir palette:** the palette is getting a *Share* command that does the same, and
  shows you the whole file before anything is sent. Until your palette has it, use Discord.
- **As a pull request:** add the folder `marketplace/<slug>/` yourself, in the format that
  [marketplace/README.md](../marketplace/README.md#a-listing) describes.

A script sent on Discord or from the palette arrives as a GitHub issue labelled `script-share`.
Tapir's issue bot then opens a pull request that adds its folder and adapts the script for public
use, by the [rules in marketplace/README.md](../marketplace/README.md#adapting-a-shared-script-for-public-use):
risky code is removed or flagged, hard-coded names become settings, and the script works in every
Archicad language and in metric and imperial units. It keeps what the script does, lists every
change in plain words, and asks you to try the adapted version and confirm that it still does what
you meant. Every pull request is reviewed before it is merged. The script is then listed on the
website's [Scripts page](https://archicad-api.com/scripts/), with your name.

Every shared script is free and open source: it is published under the MIT licence unless you
choose another open-source licence. Share only a script you wrote, or one whose author agreed to
share it.

The scripts shared so far are on the [current marketplace](https://tapir-marketplace.vercel.app/)
until they move here.

### A built-in script

Every built-in script is in every Tapir user's palette, so this folder gets a new script only when a
maintainer wants it there. A script asked for in an issue goes to the marketplace, as
`marketplace/<slug>/`, unless a maintainer asks in the issue for a built-in one
([A script requested in an issue](../marketplace/README.md#a-script-requested-in-an-issue)).

To propose a script for every Tapir user's palette instead, put it into `builtin-scripts/` and open
a pull request here. Once it is merged into `main`, it appears in every Tapir user's palette the
next time they start Archicad or reload the scripts; no Tapir release is needed. Keep it to the
standard library and the helpers above, give it a `# /// tapir` header with `changes`, and check
that it works with the released Tapir Add-On.

## Using a marketplace script in the palette

The palette is getting a window to find and install marketplace scripts. Until your palette has
it, download the script into a folder on your computer and add that folder to `localFolders` in
`Documents/Tapir/config.json`, keeping the existing entries:

```json
"localFolders": [
    {
        "displayName": "Marketplace",
        "path": "C:\\Users\\me\\Documents\\Tapir scripts"
    }
]
```

On macOS the path looks like `/Users/me/Documents/Tapir scripts`. A marketplace folder holds no
copies of `utilities/` or `aclib/`. With a Tapir Add-On newer than 2.0.0 that is fine: the palette
runs every Python script with the folder of the built-in scripts it downloaded on `PYTHONPATH`, so a
script that imports them finds the palette's copies (copies next to the script are still used
first). With 2.0.0 or older, copy `utilities/` and `aclib/` from `builtin-scripts/` next to the
script, otherwise it stops with "No module named 'utilities'". Then choose *Reload scripts...* in the palette: the script appears as
`<file name> (Marketplace)`. The website's [Get started](https://archicad-api.com/start/#marketplace)
page shows the same steps.
