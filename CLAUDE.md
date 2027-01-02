# CLAUDE.md

Guidance for Claude Code (and other AI assistants) working in this repository.

## Project overview

This repository contains the **Tapir Archicad automation package** — an open-source
project (by ENZYME-APD) that extends Graphisoft Archicad with additional JSON
automation commands and tooling. Upstream: <https://github.com/ENZYME-APD/tapir-archicad-automation>.

It consists of two main components:

- **Tapir Archicad Add-On** — in [archicad-addon/](archicad-addon/). A C++ Archicad
  Add-On that registers many new JSON commands on top of the official commands
  provided by Graphisoft. Ready to use; see installation instructions below.
  Full command list: <https://archicad-api.com/archicad-addon/>.
- **Tapir Grasshopper Plugin** — in [grasshopper-plugin/](grasshopper-plugin/). A
  Grasshopper (Rhino) plugin that exposes the above commands as visual components so
  non-programmers can use them. Work in progress.

The **official Python client** for Tapir is [multiconn_archicad](https://github.com/SzamosiMate/multiconn_archicad)
(SzamosiMate, on PyPI): the Tapir and official commands with validated inputs and typed answers, for one or
several Archicads; the Tapir MCP server is built on it. Point Python users to it (the README and the Get
started page do), and to its documentation, <https://szamosimate.github.io/multiconn_archicad/>, whose
getting started page (`getting-started/quickstart/`) starts with one Archicad and `UnifiedApi()`, not `MultiConn`; the website's first Python script tutorial
(`docs/tutorials/first-python-script/`) is the beginner's path: a multiconn_archicad script saved in
`Documents/Tapir/custom-scripts` and run from the palette, with no `aclib` download and no `config.json`. This repository has no Python client of its own: the generated one from #2987 was removed
and is not published (#3001). Do not start another one here; what Python users need from Tapir goes to
multiconn_archicad, agreed with its maintainer.

The Add-On uses the **Archicad API (DevKit)**. The API interface headers live under
[archicad-addon/Build/DevKits/](archicad-addon/Build/DevKits/) — e.g.
`archicad-addon/Build/DevKits/AC29/Support` for Archicad 29, with one folder per
supported version.

**Supported Archicad versions:** [archicad-addon/devkits.json](archicad-addon/devkits.json)
is the one list of them, each with its DevKit release. The build checks, the release,
the weekly release's asset count, the API coverage, the bots' DevKit download,
`build_all_win.bat` and the docs generator all read it through
[tools/devkits.py](tools/devkits.py). A new Archicad version needs no person:
`.github/workflows/archicad_devkit_update.yml` adds it there when Graphisoft publishes
its DevKit, with its element field table, and the bot pipeline builds, fixes and, once a
tester's runner passed it, merges it (see CI). Never change a
listed version's release on a whim: add-ons built with a later DevKit build may need a
later Archicad update.

The Add-On code is based on Tibor Lorantfy's original
[archicad-additional-json-commands](https://github.com/tlorantfy/archicad-additional-json-commands).

The current version is defined in
[archicad-addon/Sources/AddOnVersion.hpp](archicad-addon/Sources/AddOnVersion.hpp)
and [tools/package_info.json](tools/package_info.json) — keep these in sync.
It is bumped automatically after each release by the weekly release
workflow, so it is not repeated here.

## Repository layout

```
archicad-addon/          C++ Archicad Add-On
  devkits.json           The supported Archicad versions and their DevKit releases
  Sources/               Command implementations (*.cpp/*.hpp), one file per command group
  Build/                 CMake build output + DevKits/ (downloaded Archicad API SDKs)
  Tools/                 Build/packaging scripts (CMake helpers, resource compiler, signing),
                         legacy auto-update script (update_addon_and_restart_archicad.py)
  Examples/              One example per command: <GroupFolder>/<CommandName>.py (+ an aclib.py
                         shim per folder) and the aclib/ helper; shown in the command docs
  Workflows/             Scripts combining several commands into a task or tool
  Test/                  test_examples.py runs Scripts/ (regression tests, goldens in
                         ExpectedOutputs/) and smoke-tests Examples against TestProject.pla;
                         Scripts/manual/ are tests run by hand; FieldAudit/ measures in a live
                         Archicad whether a written element field takes effect (#3227)
  Installer/             Cross-platform end-user installer (tapir_installer.py, PyInstaller-packaged in CI)
  README.md
grasshopper-plugin/      C# Grasshopper plugin (.NET, produces .gha), packaged via Yak
  TapirGrasshopperPlugin/  Components/, Types/, Helps/, Resources/,
                         ToolSettings/ (API field -> Archicad GUI label tables per tool)
builtin-scripts/         Bundled automation scripts, packed into the add-on at build time
marketplace/             Shared scripts, one <slug>/ folder each (format in its README.md)
branding/                Logos, diagrams, WEBSITE_STYLE.md (the website's style rules)
docs/                    Generated docs (archicad-addon command reference),
                         api-coverage/ page of the Archicad API coverage checklist,
                         gh-coverage/ page of the Grasshopper coverage checklist,
                         field-coverage/ page of the element field coverage,
                         limits/ page of what the Archicad API cannot do (its rows one file each in
                         limits/rows/, written into the page and its limits.js by generate_limits_page.py),
                         pager/ page (Pager) of which page of the website links to which and what to link next (read from
                         the pages each time it opens, nothing generated),
                         community/ and about/ pages (growth chart, momentum, origin story),
                         ai/ page (an AI with Tapir: an MCP server or a script the AI writes) and
                         mcp/ page (the Tapir Archicad MCP server: what to ask, the set-up for each AI app,
                         questions; it loads ai.js and mcp.js, and ai/ forwards its old #anchors there),
                         roadmap/ page (with "Coming on Monday", the next release's notes read
                         from next-release.json by roadmap/next-release.js),
                         downloads/ page (the installers, and the release downloads per day,
                         file, Archicad version and Tapir version, read from downloads.json; while
                         it is open a counter and its figures follow GitHub's releases API live, the
                         one page that calls it),
                         dev/ page (for developers: the map of the pieces, and a finder of their
                         folders and files that shows each file's code at the line to read first, read from
                         main by dev.js and found by the line's text; then where to start, how to build,
                         try and test a change, and what a pull request needs and goes through),
                         test/ page, the testers' guide to the community test runner (GUIDE.md
                         in the runner's folder points to it),
                         the copies for AI assistants (llms.txt, llms-full.txt, commands.json,
                         commands.md, <page>/index.md, sitemap.xml, robots.txt; generated,
                         never hand-edited), <language>/ (de/, fr/, es/, it/, zh/, ja/, hi/: each
                         translated page translated, for search engines; generated, never
                         hand-edited), assets/share/ (the link preview images, drawn from the
                         pages), assets/fonts/ (the fonts, served by the site itself); .nojekyll, so Pages serves the files as they are
tools/                   Version bump scripts (update_version.py), package_info.json,
                         Add-On docs generator (generate_addon_docs.py),
                         schema refactor check (check_schema_refinement.py) and expanded
                         schema inspection (expand_schemas.py), both using schemas.py,
                         verbatim move of C++ definitions between files (move_functions.py)
                         and the add-on's C++ lines per command (code_size.py), for #3214,
                         ordered schema merge queue (queue_schema_refinements.py),
                         command scaffolder (new_command.py),
                         Grasshopper component scaffolder (new_gh_component.py, its icon
                         renderer pinned in requirements-icons.txt),
                         the fixed words of the commands' inputs the plugin's options lists
                         offer (generate_gh_input_options.py),
                         one-example-per-command checker (check_examples.py),
                         the checks a pull request's change reaches, which the community
                         test runner runs besides its own (related_checks.py),
                         Grasshopper GUI label table checker (check_tool_settings.py),
                         API coverage generator (generate_api_coverage.py,
                         fetch_api_coverage_github_data.py, api_coverage_rules.json) and the
                         next issue of its open items for the issue bot (api_coverage_issue.py),
                         Grasshopper coverage generator (generate_gh_coverage.py,
                         gh_coverage_rules.json),
                         Grasshopper component inventory and the parity of old Create/Modify
                         components with the tool components that replace them (gh_inventory.py),
                         element field coverage generator (generate_field_coverage.py,
                         field_coverage_rules/) and the next issue of its open fields
                         for the issue bot (field_coverage_issue.py),
                         Archicad version list reader and updater (devkits.py),
                         the test-blocker issues for checks that fail on main itself
                         (baseline_failures.py),
                         where Archicad stopped in the recent combined test builds, so the next
                         leaves out the member whose own check stopped it (bundle_stops.py),
                         Community page data (generate_community_data.py),
                         release downloads and their daily history (generate_download_data.py),
                         the repository's GitHub traffic kept beyond its 14 days (generate_traffic_data.py),
                         the test runner's download for the website (package_test_runner.py),
                         marketplace folder checker (check_marketplace.py),
                         Scripts page catalogue (generate_catalogue.py), its download counts from
                         jsDelivr's public statistics (generate_script_downloads.py), who can be supported on GitHub
                         Sponsors (generate_sponsors.py) and its plain index of
                         every script in the page, for search engines (generate_script_list.py),
                         the API limits page's rows and their translations from docs/limits/rows/
                         (generate_limits_page.py; its --check runs in the tools tests),
                         website's hand-written lists checker (check_site_lists.py; also fails
                         a page no other page's text links to, and a link into the repository or a
                         finder's file or line that is gone),
                         Grasshopper component reference (generate_gh_docs.py),
                         site copies for AI assistants (generate_llm_files.py),
                         the pages' copies in each language (generate_language_pages.py),
                         the link preview images (render_share_images.js, Node and Playwright,
                         run by hand),
                         the website's fonts, copied from Google Fonts into docs/assets/fonts/ so
                         the pages load nothing from Google (self_host_fonts.py, run by hand),
                         release notes summary (release_notes.py)
  discord-issue-bot/     Discord -> GitHub issue bot (run by .github/workflows/discord_issue_bot.yml)
    triage-command/      The Discord /triage slash command and the "File as issue" message command
                         (Cloudflare Worker that starts that workflow;
                         its Cron Trigger also starts the hourly downloads count of site_data.yml)
  share-service/         The server behind Tapir > Share a Script... (Cloudflare Worker): turns a script into a
                         script-share issue and answers My Shared Scripts; stores nothing (README.md)
.github/workflows/       CI: build checks + release pipelines for both components
```

## Archicad Add-On architecture

- **Entry point:** [archicad-addon/Sources/AddOnMain.cpp](archicad-addon/Sources/AddOnMain.cpp).
  `Initialize()` registers every command, grouped into `CommandGroup`s (Application,
  Project, Element, Attribute, Property, Classification, Navigator, Issue, Revision,
  Design Options, IFC, Library, Teamwork, Favorites, Solid Element Operation, etc.).
  Each `RegisterCommand<T>(group, version, description)` call also records the version
  the command was introduced and a human description used for the generated docs.
- **Commands** are grouped by domain into paired `*.cpp`/`*.hpp` files in `Sources/`
  (e.g. `ElementCommands`, `ElementCreationCommands`, `AttributeCommands`,
  `NavigatorCommands`, `PropertyCommands`, `IFCCommands`). All commands live in the
  `TapirCommand` namespace and are invoked via the Archicad JSON interface.
- **CommandBase** ([Sources/CommandBase.hpp](archicad-addon/Sources/CommandBase.hpp))
  is the base class. It defines the namespace, execution policy, and schema hooks, and
  provides many shared helpers — GUID <-> ObjectState conversion, coordinate/polygon
  helpers, story/floor-index resolution (`GetStories`, `ResolveFloorIndexAndOffset`),
  attribute lookup, and `Create*Response`/`Create*ExecutionResult` builders. Reuse these
  helpers when adding commands; match the existing style.
- **Schemas:** input/response JSON schemas are defined per command
  (`GetInputParametersSchema` / `GetResponseSchema`) plus shared named definitions in
  [Sources/RFIX/Images/CommonSchemaDefinitions.json](archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json)
  (loaded by [Sources/SchemaDefinitions.cpp](archicad-addon/Sources/SchemaDefinitions.cpp)), which a
  schema references with `{"$ref": "#/<Name>"}`. **Shared shapes are named definitions, never inline
  copies**, so they can't drift apart:
  - An object shape that more than one command uses, or that describes an element, attribute,
    view or other Archicad item (its details, settings, a geometry, a status), is a definition in
    `CommonSchemaDefinitions.json`, and every command that uses it refers to it with `$ref`.
  - Adding or changing a field of a shared shape changes its definition, so every command that
    uses it gets the field. Never add the field to one inline copy.
  - A change that touches an inline schema whose shape already has a definition (or a second
    command's inline copy of the same shape) replaces it with the `$ref` in the same change. A new
    command's own object shape becomes a definition as soon as a second command needs it.
  - Only parameters that are specific to one command (its own flags, a one-off option object)
    stay inline. Name definitions in PascalCase after what they describe (`WallDetails`,
    `Hole2D`), and keep their descriptions as complete as the inline text was.
  - Explain the general meaning on the shared definition or the field itself. At a `$ref`, add
    only usage-specific defaults, restrictions, effects or readback notes. The reference page
    shows the definition first, then the caller's text in a separate paragraph. Preserve both
    the meaning and the usage details when extracting a definition.
  - Moving a schema into a definition must preserve what commands accept and return. Commit
    the change on a topic branch, fetch the latest upstream main, then run from the repo root
    (replace `origin/main` if upstream uses another remote).

    ```sh
    python tools/check_schema_refinement.py --base origin/main --head HEAD --out schema-report.json
    ```

    This compares the base with the proposed merge using freshly generated schemas. It excludes
    uncommitted edits. Require an empty `structural_differences` list and review
    `annotation_differences` for lost usage details. Keep the report out of commits.
    Use `tools/expand_schemas.py` to inspect individual expanded schemas.
- **Built-in scripts:** `builtin-scripts/` is packed into the add-on while its resources compile
  (`Tools/PackBuiltInScripts.py`, the 'FILE' resource `ID_BUILTIN_SCRIPTS_FILE`), and the palette
  writes the files out to the Tapir temporary folder instead of downloading them from GitHub
  (`UnpackBuiltInScripts`), so a change there reaches users with the next release.
- **Online checks:** what Tapir does online by itself (the update lookup and the download of the
  repositories a user added and of the marketplace catalogue, at start) follows the `onlineChecks`
  setting of `config.json` (`everyStart`, `daily` (default), `onRequest`; also the Tapir > Settings... window, `SettingsDialog.cpp`, which also sets
  `askUpdatingAddOnAtStart`, `askUpdatingAddOnBeforeEachExecution`, `uvLocation` and `pythonLocation`),
  in `OnlineChecks.cpp` with its rules in `OnlineCheckRules.cpp`. What a user asks for (Check for
  Updates, Reload scripts, the Script Manager) always goes online. A new automatic request follows it too.
- **UI:** the Add-On adds a menu + palette ([TapirPalette](archicad-addon/Sources/TapirPalette.cpp)),
  an About dialog, and an auto-update/version check ([VersionChecker](archicad-addon/Sources/VersionChecker.cpp)).
  The palette's script list is Archicad's own pop-up control (`UC::PopupControl`, UC263, as in its Info Box), not
  the system's combo box. Its icons (`Sources/RFIX/Images/*.svg`) fill about 18 px of their 24, as Archicad's toolbar
  icons do, and use only the colours of Archicad's dark mode table (the DevKit's
  `Tools/Win/SVG_ColorChange_Darkmode.json`: ink `#263238`, white, the green `#06A647`, ...), so Archicad redraws
  them for its dark mode. The website's drawn palette (`.ui-icon` in `docs/start/` and the first script tutorial)
  draws the same icons in the site's colours, so a change to an icon changes it there too.
- **Auto-update:** the update is done by the Tapir Installer (see Installation). The
  Add-On downloads the installer of the latest release and starts it in update mode
  (`--addOnFile <own add-on> --versions <AC version> --archicadPort <port> --archicadPid <pid>`);
  the installer quits Archicad, replaces the add-on and starts Archicad again.
  With `--waitForArchicadExit` (needs `--archicadPid`) and `--pendingMarker <file>`
  it instead waits until that Archicad process has exited, replaces the add-on once
  (holding the update lock only for that) and does not start Archicad again; it
  deletes the Add-On's pending marker however the update ended, except on a dry run.
  The marker (`TapirPendingUpdate_<hash of the add-on path>.txt` in the temp folder) has
  five fixed lines and then `key=value` lines: the Add-On's `archicadStart`, the
  installer's `installerPid`/`installerStart`, and `alsoWaitFor=<pid> <start>` of every
  other Archicad on the same add-on file, which the installer waits for too; process ids
  are compared with their start times, as ids are reused. A waiting installer registers
  `--finishUpdate <request>` to run at the next login (Windows: a `RunOnce` value of the
  user while it waits; macOS: a LaunchAgent when it is quit by a logout), so a shutdown
  with Archicad open does not lose the update.
  *Update Tapir Automatically* in the Tapir menu (`autoUpdateAddOn` of `config.json`, off by default and never
  turned on for the user, as an update nobody asked for could replace a build they rely on) does this by itself
  (`StartAutomaticUpdate`, its rules in `AutomaticUpdateRules.cpp`): the start's online check or its saved result finds a
  newer release, the installer is downloaded on a thread and started in the waiting mode with `--automatic`, which shows
  no window and asks for no administrator rights; the marker gets `automatic=1`, and deleting it calls the update off. It
  follows `onlineChecks` and the office policy, never touches an Add-On the user cannot replace (the update is offered as
  before), and gives up on a release after three tries. Only a release build does it (`ADDON_RELEASE_BUILD`, a CMake
  option the release workflow sets on a tag), so the build a tester runs never replaces itself.
  Already released Add-Ons instead download
  [Tools/update_addon_and_restart_archicad.py](archicad-addon/Tools/update_addon_and_restart_archicad.py)
  from `main` and run it with uv (`--port`, `--downloadUrl`, `--addOnLocation`), so
  never move or rename that script, keep it standard-library only and keep its options.
  It hands off to the installer of the release it updates to when that installer has
  update mode. It detects update mode from `archicad-addon/Installer/tapir_installer.py`
  at the release tag on raw.githubusercontent.com (the release workflow builds the
  installer from the tagged commit), by the quoted `'--addOnFile'` option in the
  installer's argument parser. So neither the `'--addOnFile'` option name nor that
  file's path may change without updating the script on `main`. It updates
  the add-on itself (download and file signature check first, write check, quit,
  replace, restart) for releases without update mode, when that check cannot be made,
  on platforms without an installer, when the installer cannot be downloaded or
  started, and when the administrator prompt was declined but the add-on is writable
  without it. It is not a development tool. The script and the installer's update
  mode run one update per Archicad by locking the first byte of `TapirUpdate_<port>.lock`
  in the temp folder, so keep that name in both. After that byte both the script and
  the installer's update mode write `quitting` while they wait for Archicad to quit
  and `updating` otherwise; a second update, by either of them, tells the user to
  quit Archicad only when it reads exactly `quitting`, because quitting while the
  first update still downloads makes it fail. Keep the offset, the states and the
  texts the same in both (test_update_mode.py checks they match).

### Adding or changing a command

[tools/new_command.py](tools/new_command.py) writes the repetitive part of steps 1–5 for new
commands from a short spec (format in its docstring): the class, schemas, an `Execute` skeleton,
the registration, a starter example and a starter check. The Archicad API calls in `Execute`,
the check's real parameters and expectations, and any `Test/ExpectedOutputs/` are still written
by hand.

1. Add/modify the command class in the appropriate `Sources/*Commands.{cpp,hpp}`
   (or create a new group file and include it in `AddOnMain.cpp`).
2. Implement input/response schemas; reuse the shared definitions (`$ref`, see *Schemas* above,
   and add one for a shape a second command uses) and the `CommandBase` helpers.
3. Register it in `AddOnMain.cpp` `Initialize()` with the version it is introduced in
   and a clear description.
4. Add its example as `archicad-addon/Examples/<GroupFolder>/<CommandName>.py`: a module
   docstring (shown as the example's description in the docs' *Example* popdown, which loads the
   file from `main`) and a short script calling the command through `aclib`; the convention and
   the `<GroupFolder>` rule (group name without "Commands" and parentheses, PascalCase, e.g.
   `CustomData`, `MEP`) are in [archicad-addon/Examples/README.md](archicad-addon/Examples/README.md),
   and `python tools/check_examples.py` checks them. A script that tests behaviour goes to
   `archicad-addon/Test/Scripts/` (with its golden under `Test/ExpectedOutputs/` if
   `test_examples.py` should compare it), a multi-command task to `archicad-addon/Workflows/`.
5. Add or update a **check** for every command you add or whose behaviour you change:
   `archicad-addon/Test/checks/<snake_case command>.json`, the commands the
   [community test runner](tools/community-test-runner/) sends to an empty, untitled Archicad
   project and the answers they must give (format: its README, "Writing checks"). It is how a
   pull request gets run in real Archicad before it is merged: testers' runners test what is
   labelled `needs-test`, which the bot PR steward sets on a bot pull request once its builds are
   green and it has a check or changes `archicad-addon/Sources/` (see CI). The runners also run the
   existing checks of the commands the change reaches (`tools/related_checks.py`), but they only show
   that nothing else broke, so a change to `archicad-addon/Sources/` that changes what a command does
   brings a check of its own that fails on `main` and passes with it, and changes an existing check that
   still expects the old behaviour; the review blocks a bot pull request without one (a refactor part,
   a new Archicad version and a `release-failure` fix need none). Make the elements it needs in its own steps, and make the
   expectations catch the bug or prove the feature, not only that the command answers. The command
   check runs `tools/check_contracts.py`, which validates a check's steps against the schemas of the
   commands they call - the parameters they send and the response paths they expect - so a typo or a
   field the command does not have fails the pull request instead of the tester. A step that asserts
   a refusal sends invalid parameters on purpose and is left alone. A check that makes Archicad quit,
   so the checks after it never run, can be taken out until its issue is fixed with
   `"skip": {"issue": <n>, "why": "..."}`. Only a maintainer adds it, and that issue gets the
   `skipped-check` label. Find these checks with that label, `grep -l '"skip"' archicad-addon/Test/checks`
   or the `skipped:` lines of `check_contracts.py`. A bot never adds one. The pull request that fixes the
   issue removes the key, so its test runs the check.
6. Docs at <https://archicad-api.com/...> are generated from the registered
   descriptions and schemas by `python tools/generate_addon_docs.py` (no Archicad
   needed; same output as the `GenerateDocumentation` developer command). The weekly
   release regenerates them automatically; run it yourself to see them, never to commit them (see
   *Conventions & tips for changes*).
7. Bump the version consistently (see Versioning below) when releasing.

### Command design: expose what the API call gives, and fail when it can't

New and changed commands follow these three rules (#3114); the review checks them:

1. **Ids for another command are complete.** A command that returns ids meant to be passed to
   another command returns every id that command needs, e.g. an edge's own id from `edgeIDs`
   next to the vertex id (#3034), or the `databaseId` of the element's database.
2. **Optional API parameters are accepted.** When the Archicad API call behind a command takes
   an optional parameter or setting a user can set in the GUI, the command accepts it too, with
   the API's default when it is left out: a `databaseId` for the 2D creation commands, so a
   worksheet, detail or layout need not be opened first (#1776); the witness point location
   `API_DimBase.loc` of `CreateAssociativeDimensions`, which otherwise sat at the middle of the
   edge (#1814); `favoriteName`, `layerIndex` and `id` of `CreateMorphs`, like the other creation
   commands (#1817); and data Archicad keeps for the element, such as a stair's boundaries and
   walking lines in its memo for `GetDetailsOfElements` (#2935).
3. **No success when nothing happened.** When Archicad refuses or ignores a request (an error
   code, or a read-back that shows no change), the command returns an error item that says so,
   not success: `ModifyStairs` with `inputDirection: Inverse` left the stair `Upward` (#2940), and
   `RenameNavigatorItem` on a publisher set's root item kept the set's name (#3051). When the
   API has no way to do it at all, the error says so, and the limits page gets a row (see
   *Conventions & tips for changes*). The check proves it by reading back, and a failing check is
   fixed in the command, not by weakening the check (*Checks: never weaken to pass*).

### Checks: never weaken to pass

A check in `archicad-addon/Test/checks/` proves what the command does in Archicad; one made to pass
proves nothing. On 7-9 Dec 2026 the bots merged 185 PRs, and an audit found 42 of 139 had a problem:
rows deleted, "either outcome" `expectAny` cases, version and language gates without evidence, wider
tolerances, elements silently put on the Archicad Layer, refusals predicted, success with nothing kept.
So:

- **One expectation for every language and version.** No `expectAny` that accepts either outcome, no
  deleted row or step, no wider `tol`, to make a failure pass.
- **A version gate only with evidence**: an `${acVersion}` expression or a raised `minArchicad` only
  with results from the older version showing it behaves differently (quoted in the PR). **Never by
  language**: no `skipInLanguage` or language gate to make a check pass.
- **A check relies on nothing the template or the library's language gives** (#4003): it makes the
  attributes, elements, layouts and library parts it uses and sets the tool settings it depends on (a
  window's marker, a door's size); it finds things by what it saved, by GUID or by type, never by their
  place in a read-everything answer (`attributes[1]`), by how many the
  template has, or by a name another language translates ("General GDL Object"); it never expects an
  English text Archicad writes. German Archicad failed such checks on `main` while INT passed them.
- **A failure only in a non-INT Archicad** (GER, FRA, ...) that `main` has there too is that Archicad's
  template or a command wrong for its users: the check is made universal (above) or the command fixed,
  never weakened or gated by language. A failure the change brings there (`main` passes it in that
  Archicad: the result's `new` rows) is the change's, as in INT.
- **A refused write is put back and read back**: the command restores what it changed, and the check
  reads the element again and asserts the old values.
- **Refusals are found by read-back, never predicted**: the command applies, reads back and reports
  what Archicad did not keep; it never refuses in advance what it guesses Archicad will refuse, and
  never falls back silently (an element put on the Archicad Layer instead of the one asked for).
- **No success when Archicad kept nothing** (*Command design*, rule 3).

The add-on build check's `guardrails` job (`tools/check_guardrails.py`, main's copy) fails a PR that, in
an existing check file, has fewer assertion rows (`path` or `expr`, `expectAny` cases included), adds an
`expectAny` or a version or language gate, widens a tolerance or removes a step, or that changes the
docs the release generates (`docs/llms-full.txt`, `docs/commands/**`, `docs/limits/index.md`), and, in
an added or changed step of any check file, new ones included, that leans on the template: an item a
read-everything command (`GetAttributesByType`, `GetDatabases`, `GetNavigatorItemTree`, ...) was not
pointed at by the check, picked by its place after the first or by a
count, a library part saved by its place in `GetAvailableLibraryParts`, or a name of the international
template or library (`LOCALIZED_NAMES`) the step sends; each
finding names the file and row. `--template-audit` lists that for every check as it is. Only a maintainer, with the evidence, sets the `check-change-approved`
label (then re-runs the job), which turns the findings into a notice. Auto-merge never merges a bot PR
that changes an existing check's expectations: a person does. It labels such a PR `check-change-review` and
names the findings in a comment once per head commit, so a maintainer finds it.

## Building the Add-On

Requires **CMake ≥ 3.17**, **Python** (for DevKit download + resource compilation),
and Visual Studio (Windows) / Xcode (macOS). The Archicad API DevKits are downloaded
automatically by the build scripts.

Windows, all supported versions (downloads DevKits, then builds every version in `devkits.json`):

```bat
cd archicad-addon\Tools
build_all_win.bat
```

Single version manually (example, AC29):

```bat
cd archicad-addon
python Tools\download_and_unzip.py <devkit-url> Build\DevKits\AC29
cmake -B Build/AC29 -G "Visual Studio 18 2026" -A x64 -T v143 -DAC_VERSION=29 -DAC_API_DEVKIT_DIR="Build\DevKits\AC29\Support" .
cmake --build Build/AC29 --config RelWithDebInfo
```

Notes:
- `AC_VERSION` selects the target Archicad major version; `AC_API_DEVKIT_DIR` must
  point at the matching DevKit's `Support` folder.
- Toolset: `v142` before AC29, `v143` from AC29 (see `build_all_win.bat`).
- Build config produces `TapirAddOn_AC<version>_<Win|Mac>` (`.apx` on Windows,
  `.bundle`/`.zip` on macOS).

## Testing the Add-On

Tests are Python-based and run scripts against a running Archicad with the built Add-On
loaded, comparing to golden outputs:

```bash
cd archicad-addon/Test
python test_examples.py
```

- Requires the official `archicad` Python package (`ACConnection`) and a running
  Archicad instance; `test_examples.py` reopens `TestProject.pla` before each script, runs
  every script in [Test/Scripts/](archicad-addon/Test/Scripts/) (diffed against
  `ExpectedOutputs/<name>.py.output`) and every example in [Examples/](archicad-addon/Examples/)
  as a smoke test (`ExpectedOutputs/Examples/<GroupFolder>/<name>.py.output`, recorded on the first
  run; `EXAMPLES_NOT_SMOKE_TESTED` lists the examples that cannot run unattended). Names given on
  the command line run only those; `record_expected_output.py <name>.py` records one golden.
  `Test/Scripts/manual/` is not run.
- The scripts use `aclib/` under `Examples/` (`aclib.RunTapirCommand`); `Workflows/`,
  `Test/Scripts/` and each `Examples/<GroupFolder>/` have an `aclib.py` shim that loads it.
- Pull requests and local builds are tested on real Archicad with
  [tools/community-test-runner/](tools/community-test-runner/) (JSON checks in
  `archicad-addon/Test/checks/`). Use its `--brief` output (`prs`, `test … --brief --no-post`,
  `trial … --brief`, `check --brief`) rather than reading reports or its source. Testers' runners update
  themselves from `main` between two tests, at start and every three hours (`"autoUpdate": false` turns it
  off), so a change to the runner merged to `main` runs on their machines within hours; its skill is
  `tools/community-test-runner/claude-skill/tapir-pr-test/SKILL.md` (the same check refreshes the copy
  `setup` put in `~/.claude/skills/`; it has assistants let the runner post, never a report themselves); testers set it up with the
  website's guide, <https://archicad-api.com/test/> (`docs/test/index.html`). Runners test what is
  labelled `needs-test`: a person sets it on a PR, and the bot PR steward sets it by itself on a
  bot PR with a check or a change to `archicad-addon/Sources/` once its builds are green, so testers'
  runners install those bot builds without a person looking first (see `claude_bot_pr_steward.yml`
  under CI). A PR runs its own checks, which prove its change, and the related ones, the existing
  checks of the commands its change reaches through the helpers or shared schema definitions it
  changes, which find what it breaks elsewhere: `tools/related_checks.py`, which the add-on build
  check's `related_checks` job runs from `main`'s copy and uploads as the artifact *Tapir related
  checks* (the runner's Checks column says *2 + 7 related*). Every check (*all*) runs on `main`'s daily
  baseline, on a new Archicad version (a `claude/devkit-` branch), on a change the list can only test
  with every check (`devkits.json`, the build files, a resource it cannot follow) and on a labelled
  change no check reaches; a build from before the list runs as before (own checks, or every check
  when labelled without one). A runner tests a commit no further once it failed on one version (a failed `archicad-test/*`
  status, alone or as a member of a combined build: one failure keeps it from merging, so testers' time goes
  to its next commit), except that an INT runner still tests a commit that failed only in another language
  (below; an older status without the language is read from the result comment it links). The international Archicad decides: a trusted tester's INT pass of the head outweighs every failure
  in another language's Archicad (GER, FRA, ...), whose template, names and licence differ, on its own version
  and on the versions no INT runner tested, unless the change brought it (#4003). A runner keeps the failing
  rows of its last baseline of `main` per Archicad version and language (`remember_baseline`, at most
  `BASELINE_KEEP_HOURS` old), and a pull request's result in that Archicad lists its failures in two parts,
  `### New with this change` and `### Fails on main too in Archicad 30 GER: not this change`, and ends the
  first line's counts with `new <n>`. Another language's result has a status of its own,
  `archicad-test/AC30-GER`, so it never replaces an INT result on its version (#4063): a failure with new rows is `FAIL 3/5 GER new 2, tested by ...`, a failure like
  any other (it blocks, and no INT pass outweighs it); one with none (`new 0`, or a runner that does not say)
  is set as `...; informative only, main fails there too`, or `...; outweighed by the INT pass of AC30` when a
  trusted INT pass is there (a success that is no pass, so nothing blocks, hands over, leaves out or stops on
  it). A trusted INT pass also turns an older failure in another language's Archicad that names no `new` into
  outweighed, and starts a fresh review when the head's `claude-review` failed. A failure in another
  language's Archicad with no new rows starts no review; the review reads only a result's new rows as the
  change's, for every language, and neither blocks nor parks on the rows `main` fails too. A computer with one version in two languages (Archicad 30 GER and 30 INT)
  has an entry per language in `runner.json` (`"language"`, written by `setup`), keyed `30 INT` / `30 GER` where the
  version alone was (`ac_id`), with its own add-on list, and tests the INT one first (#4003).
  A failure the tester's Archicad language causes (a translated name, a default its template lacks) the review
  calls a German (or that language's) version issue and opens no new `test-blocker` issue for it, and
  nobody changes the check for it (*Checks: never weaken to pass*). A runner tests a PR only on the versions it needs, and numbers each result
  among them ("1 of 2 versions"), so auto-merge waits for those alone: a version none of its checks runs on
  (`minArchicad`) or its build made no add-on for is left out, a PR that changes no add-on code (only checks,
  docs, examples) runs on the tester's first version only, as `main`'s daily baseline tests that add-on on
  every version (not one that fixes an open `test-blocker` issue, which may fail on one version only), and a `Test on: AC30` line in the PR body keeps it to the versions named, for a change only
  they run (inside `#if ServerMainVers_3000`); the issue bot writes that line and the review blocks a wrong
  one. Without that line, a PR that fixes an open `test-blocker` issue (`Fixes #n` or its `claude/issue-<n>-`
  branch) runs only on the versions the issue fails on, as its title names them ("fails on main in Archicad 30
  GER", "(AC30 GER)"; a cut title, the first line of text of its body; `failing_versions`), and the combined
  build posts it no result from another version; a blocker that names no version keeps every version. A new
  Archicad version is tested on all (`plan_versions` in the runner).
- A change no check can test (a dialog, the palette, a menu, a message Archicad shows, a script in
  `builtin-scripts/`) gets a "## Try it in Archicad" section in its pull request body, steps a
  tester can follow in an empty project, and the `needs-try` label (the steward sets it on a bot PR
  that changes `builtin-scripts/` or has that section). Testers open it with the runner's *Try selected by hand*
  (`try <number>`): its build in an Archicad they see, and what they found posted as a `tapir-try:`
  comment, which sets no commit status and starts the review only when it says `PROBLEM`. A try, like
  a test, counts only for the commit it names: after a new commit the runner's row says *try again*
  (results for earlier commits say *(older commit)*), and `try_again_notice.yml` (see CI) mentions
  the people who tried it once that commit is built.
- Tests that need no Archicad at all, all standard-library `unittest`:
  `python -m unittest discover tools/community-test-runner/tests` (the runner) and
  `python -m unittest discover tools/tests` (the tooling itself: the version rewrite rules the
  release runs, schema expansion and structural comparison, the matching rules
  of the field coverage, the C++ reader of move_functions.py, which parses every source file, and the compact
  schemas Archicad gets, `Sources/SchemaCompaction.cpp`, and the file filters of `config.json`,
  `Sources/FilterPattern.cpp`, each compiled with the machine's C++ compiler, and that no workflow value
  with `${{ }}` in it nears GitHub's 21,000-character limit of one expression, over which GitHub rejects the
  whole workflow file and its runs have no jobs: a long prompt is written by a step without expressions and
  handed on as an output, as in `claude_pr_review.yml`). The add-on build
  check runs the last one on every pull request.

## Grasshopper plugin

- C# / .NET project ([grasshopper-plugin/TapirGrasshopperPlugin/](grasshopper-plugin/TapirGrasshopperPlugin/)),
  multi-targeting `net7.0-windows;net7.0;net48` (Rhino 6/7/8), output extension `.gha`.
- Components are organized by domain under `Components/` (Elements, Attributes,
  Properties, Classifications, Navigator, Issues, Teamwork, Favorites, Project, etc.),
  mirroring the Add-On command groups. Uses `Newtonsoft.Json` for the JSON interface.
- Build with `dotnet build` / Visual Studio using
  [TapirGrasshopperPlugin.sln](grasshopper-plugin/TapirGrasshopperPlugin.sln).
- Packaged for the Rhino Package Manager (Yak) as **tapir**; see
  [grasshopper-plugin/YakPackage/](grasshopper-plugin/YakPackage/) and
  `create_package_win.bat`.
- **A command's component:** `python tools/new_gh_component.py add <Command>` writes it from the
  command's schemas: the class in its group's folder, declaring its inputs and outputs for
  `Components/SchemaCommand.cs`, which does the work (one list input per field of a batch array, one
  output per field of a response array, ErrorMessages from `executionResults`), a placeholder icon
  and the icon's entries in `Properties/Resources.resx` and `Resources.Designer.cs`. Then improve
  what the plain mapping does poorly (curves, trees, value lists), draw the icon in
  `IconSource/<Command>.svg` in the style of the others there (24x24, strokes `#28292C` of 1 px on
  half pixels, white fills, the verb's sign) and render it with `icon <Command>` (needs `resvg_py`).
  `missing` lists the commands without a component; `check`, which the Grasshopper build check runs,
  fails on a placeholder icon or a missing icon resource. `grasshopper_coverage_issues.yml` (see CI)
  hands the commands without one to the issue bot.

- **Pass-through output:** a component whose name says it changes elements (`Set…`, `Modify…`, `Move…`,
  `Rotate…`, `Apply…`, … in `Component.ChangesElements`) and that takes `ElementGuids`, `Elements` or
  `ElementGuid` but gives none back gets a last output of the same name, which hands those elements on
  unchanged (`Component.AddPassThroughOutput`, filled in `AfterSolveInstance`), so such components chain and run
  in order. `Component.Read` reads a definition's outputs by their saved names, so one saved before an output
  was added opens without Grasshopper's "Output parameter chunk is missing" message.
- **Options lists:** a component's *Add options lists* menu (`Component.cs`) places a drop-down,
  `UtilitiesComponents/ArchicadOptionsValueList`, on each input that takes fixed words or a project
  item, found by `Components/InputOptions.cs` from the input's name: the fixed words from
  `Resources/InputOptions.json`, which `python tools/generate_gh_input_options.py` writes from the
  commands' schemas (the Grasshopper check warns when it is stale), and the stories, layers and other
  attributes, favorites and classification systems read from Archicad. So name an input after its key
  (`FloorIndex`, `BuildingMaterialGuids`, `ReferenceLineLocations`), and its list comes by itself.

### Naming from the Archicad GUI

Every Grasshopper component uses the names a user sees in Archicad, not the API names.
- An input, output or JSON key that stands for a setting of an Archicad tool is named after
  the English label of that setting's control in the tool's settings dialog, e.g. the wall's
  `begThickness` gets the label of its thickness control. This applies to new and changed inputs
  and outputs; existing ones are renamed when their tool component (below) replaces them.
- The labels, with the dialog panel (Group) and the panel's subheading (Subgroup), are kept per
  tool in [grasshopper-plugin/TapirGrasshopperPlugin/ToolSettings/](grasshopper-plugin/TapirGrasshopperPlugin/ToolSettings/)
  (`<Tool>.json`, e.g. `Wall.json`), checked by `python tools/check_tool_settings.py`. Take the
  labels from there; code only uses that copy.
- Never invent a label. Add a label to the table only when it is found verbatim on Graphisoft's help
  page for that settings dialog (help.graphisoft.com, the Archicad version the table names: its text
  or its dialog screenshots) or in a DevKit comment that names the control, and name the page and
  screenshot in `labelSource`; otherwise leave it `null`, and the API name is used. Capitalization
  follows the dialog (Title Case).
- Labels are unique per tool, case-insensitively, because the JSON is translated back to API
  names by label. A field belongs to exactly one Group.

### Archicad tool components (target architecture)

Elements are handled by **one component per Archicad tool** (Walls, Slabs, Columns, …) that
mirrors the tool's settings dialog. It is introduced tool by tool, starting with Walls (prototype:
`Components/DesignToolsComponents/`, `ElementToolComponent` with `WallsComponent` and its `Walls_API`
twin); new work on an element tool follows these rules:
- **Name and place:** the plural tool name ("Walls"), in the group Graphisoft puts the tool in:
  `GroupNames.DesignTools` ("Design Tools"); `DocumentTools` and `ViewpointTools` are added with
  their first component.
- **Built from the table:** a tool component derives from `ElementToolComponent`, which builds its
  JSON inputs and outputs from `ToolSettings/<Tool>.json` (embedded in the plugin); the subclass
  only names the tool, its Create/Modify commands with the keys each accepts, its geometry
  inputs and its dialog panels (`JsonGroups`). Saved definitions find parameters by position, so
  the JSON parameters come last and `JsonGroups` is append-only: never reorder or remove a panel.
  Execute checks the element type first (the Modify commands do not), and `PrepareSettings` drops
  values the commands cannot write, so a JSON read by Refresh can always be fed back.
- **Three buttons, one set of JSON objects:** *Refresh* reads (`GetDetailsOfElements`), *Execute*
  writes, *Create* makes new elements (the tool's `Create<Type>` command, starting from the tool
  defaults or the `FavoriteName` input). A tool component may remember the elements its *Create*
  made (saved with the .gh file; Walls does, `CanUpdateCreatedElements`): the next *Create* then
  modifies them instead of making new ones, and reports one that was deleted as an error rather
  than recreating it (#521). Writing and creating only happen on a button press; the
  component ignores `AutoExecute`, only *Refresh* may run automatically. Clear the request flags
  inside `SolveInstance`, where they are used, not after `ExpireSolution (true)`.
- **One JSON input and output per dialog panel:** the Group name without spaces + `_JSON`
  (`GeometryAndPositioning_JSON`, `FloorPlanAndSection_JSON`, `Model_JSON`,
  `ClassificationAndProperties_JSON`), keys are the GUI labels from the table. Only the keys given are
  written (partial updates), arrays are replaced, not merged. With N elements each JSON input holds
  0 (unchanged), 1 (all) or N items; anything else is an error.
- **Plain inputs/outputs** for what is not on a dialog panel: `ElementGuid`, `ElementID`,
  `LayerIndex`, `DrawOrder`; and **every input that defines the geometry** (drawn in Archicad), e.g.
  `StartPoint`/`EndPoint` for walls, which override the JSON on *Create*.
- **Execute and Create accept the same keys:** on the add-on side they share one apply-function
  (walls: `ApplyWallDetails`, used by `CreateWalls` and `ModifyWalls`; `SetDetailsOfElements`'s
  wall case only takes coordinates, height, offset and the thicknesses of trapezoid walls).
- **Delete is never part of a tool component**; it stays in the separate `DeleteElements`
  component.
- **On the website:** a pull request that adds, removes or changes a tool component (its group,
  the inputs that place it, or whether it has a Modify command) updates its row in the table of
  the Grasshopper guide (`docs/grasshopper/index.html`, "One per Archicad tool"), with the
  translations of any new text. `tools/check_site_lists.py` fails the build check otherwise and
  names the row to add or change.
- **Settings and Read Settings** (`ToolSettingsComponentBase`): one dialog panel of any tool as plain inputs
  (Settings, out the panel's `_JSON`) or outputs (Read Settings, from it), one per setting of the table, named by
  its label (else its API name); the tool and panel are picked in the menu. The kind of each value comes from the
  "settings" of `Resources/InputOptions.json` (`generate_gh_input_options.py`), and `OptionsKey` gives the options
  lists the API key behind each label. A label added to a table reaches them, and the tool components, at once.
- A `<Tool>_API` twin with the raw API names may exist for testing.
- The old per-command components stay until the tool component reaches parity, then get
  `Exposure` `GH_Exposure.hidden` for one release and are removed in the next. Keep a component's
  GUID when moving it. Archicad attributes (building materials, surfaces, composites, …) will follow
  the same pattern later.

## Script marketplace

Scripts shared by users live in [marketplace/](marketplace/), one `<slug>/` folder each
(`listing.json`, the script, `README.md`, optional `screenshots/`). They are never added to
`builtin-scripts/`. [marketplace/README.md](marketplace/README.md) is the format (with
[listing.schema.json](marketplace/listing.schema.json)), the `# /// tapir` header and its
`changes` key, and the rules for adapting a shared script for public use. An issue labelled
`script-share` becomes one pull request adding its folder, adapted by those rules, keeping what
the script does, listing every change in plain words and asking the author to confirm it. The issue
is public and holds the file as it was sent, so the adapted folder, the commits, the pull request and
the comments leave out anything confidential (client, project, office and company names, trademarks,
internal paths and codes) and say only what kind of thing was removed, never the removed text.
A new script *requested* in an issue also goes to `marketplace/<slug>/` (listing `author` the
person who opened the issue: `name` their GitHub profile name, else their login, and `github` their
login; README "Requested by @<login> in #<n>, written with the Tapir issue bot."; an issue the Discord
issue bot opened credits the Discord user it names: `author` `name` their display name and `discord`
their user name, README "Requested by <name> on Discord in #<n>, ..."; an issue the share service
opened, marked `<!-- tapir-share-service: v1 -->`, is credited as its **Credit:** line says: a GitHub
user as `author.github` and a `Co-authored-by` trailer with their no-reply address, a name as
`author.name` only, nobody as `author` `Tapir` with "Shared anonymously from Archicad" in the README;
the service's own account is never credited or tagged, and the person reads the bot's comments in
Archicad, *Tapir > My Shared Scripts...*), in one pull request with
the whole script, as every issue is, because it is tested in Archicad as a whole; `builtin-scripts/` gets a new script only when a maintainer
asks for it in the issue. A marketplace script may import `utilities`/`aclib` of `builtin-scripts/`,
which are copied next to it when it is installed, so keep those helpers backward compatible.
`python tools/check_marketplace.py` checks every folder against marketplace/README.md (the add-on
build check runs it on every pull request); `tools/generate_catalogue.py` lists the folders on
`main` that pass in `catalogue.json` (`site_data.yml`, `site-data` branch), which the website's
Scripts page reads, so a merged script is listed within minutes and a wrong listing is left out.
A version's `url` in the catalogue is its entry file on jsDelivr's CDN at its commit
(`cdn.jsdelivr.net/gh/<repo>@<commit>/...`), where the Script Manager installs it from (with the README
and screenshots it shows; from raw.githubusercontent.com at the same commit when jsDelivr cannot be reached, #4054), so jsDelivr's public per-file statistics count the downloads without
Tapir seeing anyone: `tools/generate_script_downloads.py` adds each script's `downloads` to the
catalogue, and the Scripts page opens most downloaded first. Keep the address on a CDN that
publishes counts, and the README's "Privacy" section naming every host the add-on contacts.
The page also holds a plain index of the same scripts for search engines, which the weekly release
writes again with `tools/generate_script_list.py`; a script pull request need not touch it.

## Versioning

Version lives in multiple places that must stay in sync:
- [archicad-addon/Sources/AddOnVersion.hpp](archicad-addon/Sources/AddOnVersion.hpp) (`ADDON_VERSION`)
- Grasshopper `.csproj` `<Version>`
- [tools/package_info.json](tools/package_info.json)

Use the helper to bump: [tools/update_version.py](tools/update_version.py)
(or `tools/update_version.bat`). Commands also carry the version they were introduced
in, as the second argument to `RegisterCommand<>` in `AddOnMain.cpp`: use the version
`main` currently carries (in `tools/package_info.json`).

`main` always carries the next patch version (1.6.1 after 1.6.0). The weekly release
decides its kind by what it changes since the last release (semantic versioning,
`tools/release_notes.py --release-type`, which also says why in the run's summary): a major
release (1.6.1 ships as 2.0.0) when it removes something people use, a JSON command, a
Grasshopper component (by its GUID, so a moved or renamed one is fine), an input parameter or a
field of an answer (compared in the expanded schemas of the last tag's command reference and one
generated for the release), or after a merged PR labeled `major-release`; a minor release (1.6.1
ships as 1.7.0) when it adds a JSON command (a new `RegisterCommand<>` in `AddOnMain.cpp`), a
Grasshopper component (a new `*Component.cs`) or a marketplace script; a patch release (1.6.1
ships as 1.6.1) when it only fixes and changes what was there. An input that is now required or
no longer takes a value mostly fixes a call that never worked (#3114): the release notes list it
under "May need your scripts updated", with what was removed, but it does not make the release
major. So a change that removes a command, component, parameter or answer field makes the next
release major, also a component that was hidden for a release first (*Archicad tool
components*); a component that keeps its GUID may move or be renamed. A version set by hand on
`main` that already has the form of the kind (2.2.0 for a minor) ships as it is. For a minor
or a major release the
workflow rewrites the version files, so new commands keep using the version `main`
carries. Every release also gives the commands it is the first to contain its own
version (`tools/update_version.py --introduced-in <version> <previous tag>`), whatever
they were registered with: a pull request written before a minor release and merged
after it still carries the skipped version. The `major-release` label is optional; it forces a
major release for a change the rules above do not see.

## Release notes

Users read the weekly release notes to learn what they can do now. A commit that changes what
the users of the add-on, its palette scripts or the Grasshopper plugin notice ends its message with
a trailer, in the same last paragraph as `Co-authored-by:` (one in a paragraph of trailers of its own is
read too): one sentence in plain words for an
architect, naming the command or the menu item.
- `Release-note:` for something new or changed (a command, a setting, dialog, menu item or palette
  feature, a script): what they can do now, e.g. `Release-note: GetModelSummary counts the elements
  of a project per type, story, layer and classification in one small answer, so an AI assistant
  reads a large model without spending its tokens.`
- `Release-fix:` for a bug they could hit that is fixed: what no longer goes wrong, e.g.
  `Release-fix: CreateAnalyticalSupports creates its supports again instead of failing on every one.`
- `Release-highlight:` for one of the week's headline features (a new palette feature, a set of
  commands with a new use), instead of `Release-note:`. Only a person writes it; bots never do. It
  may also go in the merge commit's message, written in GitHub's merge dialog (the other two are
  read only from the pull request's own commits).

A change only to CI, the website, tests, docs or the bots gets none, nor does each fix-up commit of
the same change. The notes are short, as they are what most users read: `tools/release_notes.py`
shows under "What's new" the highlights first, in bold, then the notes, at most ten lines in all,
grouped by what the user works with: *In Archicad* (palette, Script Manager, menus, dialogs, installer,
updates), *Scripts* (built-in and marketplace), *Grasshopper*, and *For scripts and AI assistants* (the
commands), each heading with its count of new scripts, components or commands; it picks the group from
the note's words, so a note for the plugin starts with "Grasshopper:" and one for the palette names it.
Under "Fixed" come at most three fixes, each oldest first and once, and the rest is folded, as are the
new commands, by name per command group; links, @-mentions and HTML are taken out, and a line over 200
characters is cut to its first sentence. Write one line per feature, not one per parameter.
A wrong line already pushed is not fixed by rewriting history (the bots may not): a later commit
carries `Release-withdraw: <hash of that commit>` (at least 7 characters) with the right line, and
`release_notes.py` leaves out every line of that commit; the review asks for that, and the
steward's fix round writes it, in an empty commit when nothing else changes.
`release_notes.py --json` writes the same lines, groups and counts for the commits of `main` since
the last release as `next-release.json` (`site_data.yml`, every hour), with the version the release will
carry (`next`, by the same rules as the release; a `major-release` label is not seen), which the Roadmap page shows
as "Coming on Monday", so what a commit's trailer says is on the website within the hour.
The issue bot writes `Release-note:` and `Release-fix:` trailers too (its prompt in `claude_issue_triage.yml`).
On a bot PR that changes what users notice (`archicad-addon/Sources/`, `builtin-scripts/`,
`grasshopper-plugin/`, `marketplace/`) and has none, the review blocks with the sentence it suggests, and
the steward's fix round adds the trailer (in its fix commit, or alone in an empty commit). When nothing
merged since the last release has a line, the Roadmap page says so instead of hiding "Coming on Monday".

## CI

In a fork these workflows do not run on their own: a job that an event or a schedule can
start requires this repository or the fork's variable `RUN_ACTIONS=true` (the weekly release
and the Discord issue bot keep their own repository check). Give a new such job the same
condition, and also a job with `!cancelled()` or `always()` that would run after it is skipped.

GitHub Actions in [.github/workflows/](.github/workflows/):
- `archicad_addon_build_check.yml`, `grasshopper_plugin_build_check.yml`,
  `installer_build_check.yml` — PR build checks for each component, also run
  on pushes to `main` and by `workflow_dispatch` (which the bot PR steward
  uses); a newer push to a pull request cancels its superseded runs. The add-on
  check also runs `tools/check_examples.py` (one example per command), `tools/check_contracts.py`
  (every `Test/checks` step against the schema of the command it calls),
  `tools/check_marketplace.py` with `tools/generate_catalogue.py --self-test`, and
  `tools/check_site_lists.py` (the website's hand-written pages against the code, and that every page
  is linked from another page's text, not only the header or footer), and its `guardrails`
  job runs `tools/check_guardrails.py` on pull requests (*Checks: never weaken to pass*). The installer
  check also runs `Installer/test_update_mode.py` and syntax-checks the legacy
  auto-update script; the Grasshopper check runs `tools/new_gh_component.py check` (no
  placeholder icon, every icon with its PNG and resource entries).
  A pull request (or the steward's dispatch on a branch) whose changed files are
  all in the skip list of [.github/actions/build-gate](.github/actions/build-gate/action.yml)
  — `docs/**`, `archicad-addon/Test/**`, `archicad-addon/Examples/**`,
  `archicad-addon/Workflows/**`, `marketplace/**`, `branding/**`, `**/*.md`, but never
  `builtin-scripts/**`, which the add-on carries — skips the add-on, installer and Grasshopper builds: a cheap
  `changes` job gates `build_win`, `build_mac`, `build_installer` and the Grasshopper check's
  `build` by `if:`, so
  their checks still appear as skipped, which the steward, auto-merge and required
  checks count as passing (not `paths-ignore`, whose missing checks would hang
  them). `build_win` still runs when `archicad-addon/Test/checks/` changed, for the
  community test runner. A push to `main` skips the same way, measured against the last green build
  of `main` of that workflow, not the previous commit (a newer push cancels the older run, so a
  website-only merge would otherwise hide the code merge before it); the release workflows always build.
  GitHub runs at most 5 macOS jobs of the organisation at once, so on pull requests and
  dispatches on a branch `build_mac` builds only the oldest and newest Archicad in
  `devkits.json`. Windows builds them all: the version-specific code (`#if ServerMainVers_…`, the
  DevKit's API per version) is shared by both systems, so the Windows build of a version catches
  its compile errors for the Mac too, and most community test results come from Windows testers.
  `main` builds every Mac version; the community test runner skips a Mac version a pull request
  did not build. `build_installer` runs only
  when the change touches what it reads (`installer` output of build-gate: `Installer/**`,
  the legacy update script, `tools/package_info.json`, its workflow, build-gate), the
  Grasshopper check's `build` likewise (`grasshopper` output: `grasshopper-plugin/**`, its
  workflow, build-gate), and a newer
  push to `main` cancels the add-on and installer runs of the older one; when a build of `main`
  then fails, its `suspects` job (`.github/actions/main-build-suspects`, no model) lists the pull
  requests merged since the last green build of `main` in the run's summary. `build_mac` builds
  with Ninja and ccache, not Xcode: the cache `main` saved serves every source file a pull request
  did not change (one fixed file date for the sources and the DevKit keeps the precompiled header
  the same between runs), only pushes to `main` save it (when more than 5 files were compiled
  again), its `prune_caches` job (no checkout, `actions: write`) then deletes every older copy of
  each cache, so the 10 GB of cache hold one copy per name and the Intel caches are not evicted
  first, and the release still builds with Xcode from scratch, its Mac jobs always on Intel
  (`macos-15-intel`). `build_mac` builds on Apple silicon
  (`macos-latest`; AC25 always on Intel), except while GitHub is short of Apple-silicon runners:
  when a Mac job of the repository has waited more than 5 minutes for one, the `devkits` job sends
  the run's Mac jobs to Intel (`macos-15-intel`, the same universal add-on), with a cache of their
  own (`ccache-macintel-…`, as ccache's compiler check names the host's chip) that a nightly run
  (`schedule`, Mac only) keeps current. That choice is made before the jobs start: when GitHub runs
  short only later, a Mac job ends cancelled without ever getting a runner ("not acquired"), and the
  `mac_fallback` job (no checkout, no model) starts the build check again on the same branch with
  `mac_runner: intel`, whose check runs replace those of the run it follows (never from an Intel run,
  a fork's pull request or the nightly run). A dispatch chooses with its `mac_runner` input
  (`auto`/`arm`/`intel`); one on `main` also saves the cache. Intel always was #3319, reverted for
  its cold builds of up to 11 minutes. `build_win` does the same with Ninja
  and ccache in depend mode (`CCACHE_DEPEND`, reading MSVC's `/showIncludes`, so an empty cache
  costs about what Visual Studio does), the precompiled header kept and `/Z7` debug info; the
  release still builds with Visual Studio. Both compare the compiler by content or version, not
  date (`CCACHE_COMPILERCHECK`), as a new runner image dates the same compiler anew.
  Its `schema_compare` job (pull requests and dispatches that build) compares every command's
  validation rules with the base (`tools/check_schema_refinement.py`) and puts the C++ lines per
  command before and after in the job summary (`tools/code_size.py`). It fails only a refactor:
  a pull request labelled `refactor`, or one whose body says `Part <k> of <N> of #<n>` for an
  issue in the `REFACTOR_ISSUES` repository variable (default `3214`), must not change what any
  command accepts or returns; for any other pull request it is a report.
  Its `related_checks` job (the same events, when the Windows build runs; never fails the run) lists
  the checks the change reaches with `main`'s copy of `tools/related_checks.py`, so a pull request
  cannot narrow its own tests, in the job summary and the artifact *Tapir related checks*, which the
  community test runner reads.
- `archicad_addon.yml`, `grasshopper_plugin.yml` — release/publish pipelines.
  `archicad_addon.yml` also builds the Tapir Installer executables
  (`TapirInstaller_Win.exe`, `TapirInstaller_Mac.zip`), and attaches them a second time
  under versioned names (`TapirInstaller_Win_<version>.exe`, `TapirInstaller_Mac_<version>.zip`,
  #1646), and a third time as `TapirInstaller_Win_office.exe` and `TapirInstaller_Mac_office.zip`,
  which only the office update scripts (`docs/downloads/office/`) download, so the Downloads page
  counts their installs apart; `weekly_release.yml` expects two assets per version in `devkits.json`
  plus these six installer files (`EXPECTED_ASSETS`). The add-on carries its version as a resource
  (Windows VERSIONINFO written by `Tools/CompileResources.py`, macOS
  `CFBundleShortVersionString`), which the installer shows. The Mac installer is
  universal2 (Intel and Apple silicon): both workflows build it with the
  python.org Python pinned in their `env` (keep the two the same) and check it
  with `lipo`. The Windows installer is code signed by SignPath (certificate by
  SignPath Foundation): on a release tag `build_installer_win` waits for a manual
  approval in SignPath, then `release_installer_win` attaches the signed file to
  the draft (split so SignPath never holds a write token); the weekly release
  waits for both. A failed or unapproved signing never blocks a release: the
  unsigned installer is attached instead, and the release notes say so (the
  SignPath footer only appears on signed releases). SignPath requires the exe's ProductName `Tapir` and
  ProductVersion = the release version, which `Installer/write_version_file.py`
  writes; the installer build tools are pinned in
  `Installer/requirements-build.txt`, used by both workflows. The README's
  "Code signing policy" section is required by the SignPath Foundation.
- `weekly_release.yml` — tags and releases `main` every Monday when it changed
  (see Versioning for which version it ships), unless the repository variable `RELEASE_SKIP_UNTIL`
  holds a later date (`YYYY-MM-DD`, UTC; the Tuesday after a Monday skips that week): a scheduled run
  then does nothing and says so in its summary, a value that is no date skips too, and a run a person
  starts still releases; first regenerates
  `docs/archicad-addon` with `tools/generate_addon_docs.py`, then the Grasshopper
  component reference `docs/grasshopper-components` with `tools/generate_gh_docs.py`
  (a failure there only warns), then the index of every marketplace script in the Scripts page
  with `tools/generate_script_list.py` (plain links and summaries for search engines, which
  `scripts.js` hides when the schedule appears; a failure there only warns), then the pages' copies in each
  language with `tools/generate_language_pages.py` (a failure there only warns), then the site's copies
  for AI assistants with `tools/generate_llm_files.py` (`llms.txt`, `llms-full.txt`,
  `commands.json`/`.md`, an index with one file per command group under `docs/commands/`
  that holds every command's schemas, Grasshopper components and example, each page as
  `index.md`, `sitemap.xml`, `robots.txt`; a failure there only
  warns), and pushes them to `main` when they changed (never hand-edit those docs).
  Run the scripts yourself only to see their output, never to commit it; `--check` reports stale files.
  A release that stops on a failed build job (not a runner that never started)
  opens one `release-failure` issue for its version, with the failed jobs and
  their error lines, and starts the issue bot on it (`request_fix` job;
  `RELEASE_FIX=false` turns it off; at most `RELEASE_FIX_MAX_ATTEMPTS`, default 2,
  issues per version reach the bot, then `needs-maintainer`; `RELEASE_FAILURE_NOTIFY`
  is appended as a cc). Its fix is merged without a test in Archicad (see
  `claude_auto_merge.yml`), and the merge starts the release again. An unpublished
  tag left on an older commit is deleted with its draft releases and the fixed
  `main` re-tagged under the same version, only when that version has no published
  release and no Grasshopper pipeline run on the tag that reached (or may still reach)
  its "Deploy yak package" step, the push to yak; a run that failed before it pushed
  nothing. Otherwise the run stops and asks a person, as before. A dry run only reports
  that deletion. A rehearsal (dispatch with `rehearsal`, on `main` or any branch) times a release
  without making one: its own job regenerates the docs and writes the notes in its checkout, runs
  both pipelines on the branch (off a tag they only build: no draft, signing or yak push) and puts
  each stage's time and each job's runner wait and run time in the summary; it has its own
  concurrency group, and `grasshopper_coverage_issues.yml` ignores it (`Release rehearsal` run name).
  The release notes are the installer links, a short summary written by
  `tools/release_notes.py` ("What's new": at most ten lines from the `Release-highlight:` and
  `Release-note:` trailers of the commits since the last release, see *Release notes*, grouped by
  what the user works with, each group's heading counting its new scripts, components or commands;
  "Fixed", at most three lines from the `Release-fix:` trailers; the new commands folded, by name
  per command group; one line thanking who made the pull requests and welcoming the new
  contributors; and the compare link) and the code
  signing line, not GitHub's list of every pull request, which is used only when the summary
  cannot be written.
- `language_pages.yml` — on a push to `main` that changes a page, a dictionary of
  `docs/assets/i18n/`, `site.js` or the script, writes the copies of the translated pages in each
  language again with `tools/generate_language_pages.py` (`docs/<language>/<page>/index.html`:
  the page translated the way `site.js` does it in the browser, with its own canonical address,
  `hreflang` alternates, `<html lang>` and link preview; `sitemap.xml` lists them as alternates) and
  pushes them to `main` with `GITHUB_TOKEN`, which starts no workflow, while GitHub Pages publishes
  it. Search engines read the copies; the English pages still translate themselves in the browser,
  and on a copy `site.js` takes the page's language and its language menu opens the other copy. No
  model, never pull request code; `LANGUAGE_PAGES=false` turns it off.
- `claude_issue_triage.yml` — the issue bot. Every newly opened issue (`fix` job) and
  every new human comment on an issue (`reply` job), from anyone, runs Claude with
  write access: it answers, closes verified already-fixed issues, or opens a
  ready-for-review PR on a `claude/issue-<n>-…` branch with `Fixes #<n>`, and asks
  the issue's author (tagged) to verify it in Archicad. When only running Archicad can
  tell what is wrong (which input crashes, what a dialog does), it does not ask the
  reporter to try variants: the PR carries a check that tries them, the cases that
  should work first and the reported one last, dialogs opened with `SetDialogAutoClose`
  and `OpenSettingsDialog` (#3645), and the testers' runners answer. Its commits end with a
  `Co-authored-by:` trailer for the person who opened the issue (their GitHub
  no-reply address, worked out by a step without a model; none for issues a bot
  opened) and its PR body says `Reported by @<login>`, so the reporter is
  credited when the PR is merged. An issue is always one PR, however large, never
  split into parts (until Dec 2026 it was, with `<!-- claude-split-plan: -->` comments and
  `Part <k> of <N> of #<n>` PRs on `claude/issue-<n>-part<k>-…` branches: parts conflicted
  once one was merged, a part that needed another could not be tested alone, and each wrote
  a release-note line for half a feature). A fix too large for one run pushes what builds
  and says what is still to do; the review blocks a bot PR that leaves part of its issue
  undone, so the steward's fix rounds finish it in the same PR. An issue of several
  defects is one PR fixing all of them, as `Fixes` closes it, unless its pieces are genuinely
  independent: each works and is proven by a check of its own without the others, changes other
  commands, functions and schema definitions than every other, and is worth shipping alone. Then
  the run opens no PR but asks for two to six child issues in a comment ending with a
  `<!-- claude-child-issues: <nonce> [JSON] -->` block, and the `children` job (no model; only the
  Actions bot's comment of that run, with its nonce, counts; never for an issue that already has
  sub-issues or is a child itself; @-mentions neutralised by a zero-width space; `CLAUDE_CHILD_ISSUES=false` turns it off)
  opens them as GitHub sub-issues ending with `<!-- claude-child-of: <n> -->`, labels the parent
  `split-into-issues` and starts the bot on each, so each gets its own PR, test and release-note
  line; the first child it cannot open or link as a sub-issue stops it (an unlinked one is closed
  again, the parent stays unlabelled and gets a comment for a maintainer, and the job fails). A child issue credits and tags the parent's reporter (the bot, the steward's test-build
  comment), once GitHub confirms it is the parent's sub-issue; the hourly `close-split` job closes
  the parent when every child is closed, and the review blocks a child's PR that changes the same
  code as a sibling's open PR. On an issue with an old split
  plan the bot plans no more parts: what no open or merged part brings goes into one PR. No label
  is needed; applying `claude-fix` re-runs `fix` on an existing issue, and a
  `workflow_dispatch` with an `issue_number` runs it on that issue. Its header
  documents the security bounds and the repository rulesets they rely on.
- `claude_pr_review.yml` — the PR review bot. Reviews on open/push and re-reviews on
  any human PR comment, and on a community test result that failed (a `tapir-test:` comment
  with FAIL and something scored; a PASS starts none): it then names the cause of each
  failing check and blocks when the change or its check must change, which on a bot PR
  starts the steward's fix round. It also blocks a bot PR that changes what users notice and has no
  `Release-note:` or `Release-fix:` trailer (see *Release notes*), one with `Fixes #<n>` that leaves
  part of issue #<n> undone, as that one PR is all the issue gets, and a child issue's PR that changes
  the same code as an open PR of a sibling child issue. When every failing row of a trusted tester's test of a bot PR's
  head has a cause outside the change (a setup step Archicad refuses, a bug `main` has too, the
  tester's Archicad), the review passes but names the issue that failure belongs to: an open one
  (it searches the `test-blocker` label), or a new one it writes, which its `verdict` job (no
  model) opens with that label and hands to the issue bot. That job then parks the PR with the
  steward's `steward-fix` status "waits for #N" and says so on it (at most two issues per PR, then
  `needs-maintainer`; `TEST_BLOCKER_PARK=false` turns it off). The steward's sweep lifts a park on an open issue once the head has a
  trusted tester's INT pass and no failed test status left (an INT pass that came later outweighed the failure,
  #3932), as the pending status would keep auto-merge from it for good. A park takes back the steward's own earlier
  hand-over (`needs-maintainer` set by the automation for a failed test no review had traced, or for a fix
  run that found nothing to change), as the steward leaves a labelled PR alone and would never merge `main`
  in once #N is fixed; a label a person set, or one for spent fix rounds, stays. Never for a check the PR adds or changes: a
  failing row of its own check (setup steps included, its `scratch project` rows not) is the change's own,
  which the verdict job, without a model, makes blocking for a trusted tester's failed test of the head, and
  says so on the PR (reviews of #3676 passed its own check that could never make its Symbol label). Never on the issue the PR itself fixes
  (`Fixes #N`): that failure is the PR's own, so the verdict job records it as blocking, lifts such a
  park and the steward starts a fix round. Any other blocking review of a head parked on an issue
  lifts the park too, as the failure it found is the change's own; a failure outside the change that
  remains parks the fixed head again. The steward merges `main` into it
  with Update branch once #N is closed as fixed, so the testers test the fix with the change, and
  hands it over when #N is closed without one. What a person with write access, or the tester the bot asked to try
  the build, asks for in the pull request's conversation blocks too, over every later head, until the head does it or a
  person with write access says there to leave it out or move it to another issue: `.github/scripts/review_requests.py`
  lists their comments, the review says in a marker what became of each, and a step without a model makes a clean
  verdict blocking while one is open (#4444). It does so without re-posting open findings, and resolves the threads it
  opened once the change or the discussion settles them. Automatic events skip
  drafts; a manual dispatch with `pr_number` can review a draft. It records its verdict on every PR
  as the `claude-review` commit status (set by a job without a model, from a nonce-tagged marker in
  the review), which auto-merge requires on the issue bot's PRs and on a person's labelled
  `needs-test` or `needs-try`; parking on a test-blocker and the steward are for bot PRs only.
- The Claude jobs of `claude_issue_triage.yml` (`fix`, `reply`),
  `claude_bot_pr_steward.yml` (`fix`) and `claude_pr_review.yml` get the DevKit
  headers of every version in `devkits.json`, and the C/C++ sources of the newest
  DevKit's Examples, in `archicad-addon/Build/DevKits/` before Claude starts, from
  the cached [.github/actions/download-devkits](.github/actions/download-devkits/action.yml)
  (which `api_coverage.yml` uses too).
  The steward and the review load that action from a checkout of the workflow's own
  commit, never from a pull request's branch; they read the pull request's
  `devkits.json` (data only), so a PR adding a version has its headers.
- `archicad_devkit_update.yml` — weekly (Wednesdays): when Graphisoft has published the DevKit of
  an Archicad version newer than the newest in `devkits.json` (its first public
  build, x.3000 or later, with Windows and macOS zips), `tools/devkits.py update` adds
  it there and to the README's download table, and this opens a bot PR on a
  `claude/devkit-<version>-<release>` branch and starts the steward. The pull request also adds the
  new version to the element field table (`tools/generate_element_field_table.py --update`, from the new
  DevKit's headers), without which `GetElementFields` and `SetElementFields` would answer that they are
  not available there and the field coverage would not see its new fields; the tools tests fail a table
  without the newest version in `devkits.json`, so the steward regenerates it when the workflow could
  not. The steward builds it and fixes what the new DevKit breaks. As it changes `archicad-addon/Sources/`,
  testers' runners test it with every check, and auto-merge merges it after a trusted tester's pass like
  any tested bot PR. `devkits.json` is a release critical path, so
  auto-merge (the PR Smasher) lets a bot PR through with it only when the file is `main`'s with new
  versions appended (ascending, each `NN.NNNN` of its own version, nothing else
  changed) and the branch is named after the newest one. `DEVKIT_UPDATE=false`
  turns it off.
- `claude_bot_pr_steward.yml` — drives the issue bot's PRs to mergeable without a
  maintainer (their `GITHUB_TOKEN` pushes start no runs): an hourly sweep, also
  started by the issue bot, the review and every build check that finishes on a `claude/` branch
  (its last job, `start_steward`, dispatches the sweep, which waits for that run to end: GitHub
  starts no `workflow_run` for a run `GITHUB_TOKEN` started, and the steward starts these builds),
  as GitHub drops most of the hourly runs (sweeps start at least `BOT_PR_SWEEP_MIN_SPACING`,
  default 2, minutes apart while `BOT_PR_SWEEP_ROOM`, default 50, percent of the token's REST and
  GraphQL limits is left, else `BOT_PR_SWEEP_SPACING`, default 20: a later start waits, so a tester's
  result or a finished build is acted on within minutes and the shared API limit holds; a sweep reads all
  open pull requests in one GraphQL query per 25, their head's statuses and check suites included,
  so one that is green, reviewed and has its test build links (or built no add-on to link), which
  the commit status `steward-test-build` marks, costs no further call), dispatches the build checks and the
  review on each new head, links the built add-on in a comment asking the
  issue's author to test it in Archicad, labels it `needs-test` when it has a check
  file or changes `archicad-addon/Sources/` (for the community test runner, see below) and
  `needs-try` when it changes `builtin-scripts/` or its body has a "## Try it in Archicad"
  section, and starts a `fix` run on a failed build,
  a blocking review or a conflict with `main`, at most
  `BOT_PR_MAX_FIX_ROUNDS` (default 6) times, on at most `BOT_PR_SWEEP_BATCH`
  (default 15) PRs per sweep. Then
  it labels the PR `needs-maintainer` and stops; removing the label hands the PR
  back with its fix round and review counts reset. A PR whose head failed a community test that no review
  blocked or parked on an issue is handed over the same way once the review of that test has had its turn,
  as nothing would merge it otherwise (#3676), except an INT failure whose every row `main` fails too (its status
  says `FAIL 3/5 INT new 0, ...`, #4443): the sweep parks that head on the open `test-blocker` issue that names one
  of its failing checks, or waits up to three days for one to be opened, unless the check is that of the
  `test-blocker` issue the PR itself fixes; when such an issue was fixed after the `main` the head carries, it merges
  `main` in at once. No PR stays parked, on an issue or another PR, longer than `BOT_PR_PARK_MAX_DAYS` (default 7): it is
  handed over then, as the fix it waits for may itself wait for a person. Handed over too is a PR parked on an issue whose fix is parked on this PR's own
  issue, as neither can move until one carries the other's change (#3663 and #3716). A part of a split from before the
  issue bot stopped splitting (`Part <k> of <N> of #<n>`) parked on #<n>, its own issue, because its failing rows are another part's share, waits for the other parts instead:
  once one of them is merged, the sweep merges `main` in for a new test; with no other part open it is handed over to be
  merged by hand, as a later part may wait for its merge (#3917). `BOT_PR_STEWARD=false` turns it
  off; `needs-maintainer`, `do-not-merge` or draft takes a PR out of its hands.
  `main` is merged in by the model and pushed with `GITHUB_TOKEN`. When `main`
  brings changes under `.github/`, which `GITHUB_TOKEN` may not push, the model
  only commits the merge and the `relay` job (no model, a checkout of `main`
  without credentials, the commits as a git bundle) pushes it with the
  `STEWARD_MERGE_TOKEN` secret, a fine-grained token of this repository only
  (Contents, Workflows and Pull requests read and write), after checking that
  the old head and the merged `main` are ancestors of the new head and that every
  file under `.github/`, `tools/`, `archicad-addon/Tools/` and
  `archicad-addon/Installer/` is `main`'s where `main` changed it since the merge
  base, else the old head's; the sweep's Update
  branch (a fixed test blocker, a branch older than its builds' dispatch trigger)
  uses the same token. A step without a model checks the merge first and hands
  the PR over at once (`needs-maintainer`, asking a person to merge `main` in
  with "Update branch" or by hand and then remove the label) when the merge
  conflicts under `.github/`, `tools/`, `archicad-addon/Tools/` or
  `archicad-addon/Installer/`, which never go to the model, or when `main` brings
  changes under `.github/` and the secret is not set. A person's push
  starts the build checks itself, so the sweep counts runs queued on a head as
  started. A fix run that pushes nothing ends its comment with
  `<!-- steward-fix-outcome: <outcome> <nonce> -->`: `transient-ci` re-runs the
  failed build jobs and `review-disputed` starts a fresh review (each at most
  twice per PR), `waits-for:#N` parks the PR without a label (commit status
  `steward-fix` pending) until PR #N is merged (or, set by the review for a failed test, until
  issue #N is closed as fixed, when the sweep merges `main` in; the sweep holds `contents: write`
  for that Update branch only); `merge-blocked`, `stuck` or no
  marker hands it over at once.
  The `needs-test` label is set by the sweep, which runs no model, only on the
  bot's own PRs (`claude/` branches of this repository, opened by the Actions bot),
  only once every build check of the head is green, and only when the PR adds or
  changes a file in `archicad-addon/Test/checks/` or `archicad-addon/Sources/` (the
  runners run its own checks and the related ones, see *Testing the Add-On*). It is never removed by the
  steward. That label is what testers' community test runners poll, and they
  install the PR's built add-on on their own machines: so a bot PR's native code,
  written by a model from public issue text, reaches testers' Archicads with no
  person looking at it first, also for every later head the bot pushes and the
  build check builds. The maintainers chose this (#1138) so bot PRs get tested
  before they are merged; a person takes a PR out of it by removing the label
  (the next green head sets it again unless the PR is also labelled
  `needs-maintainer` or `do-not-merge`, or is a draft).
- Model tiers of these three Claude workflows, from repository variables
  (aliases, so each tier follows new models): `CLAUDE_LIGHT_MODEL` (default
  `sonnet`) for issue replies and PR re-reviews, `CLAUDE_MODEL` (default `opus`)
  for issue fixes, first reviews and steward fix rounds, and
  `CLAUDE_ESCALATION_MODEL` (default `best`) only for the last steward fix round
  and one retry of an issue fix that did work but left no comment or PR.
- The subscription's usage limit (#977): at most `CLAUDE_MAX_RUNS` (default 8)
  Claude runs of these workflows call the model at a time, oldest first; a run
  the API refuses on its first turn fails in its "Stop on a refused run" step
  with the error in its job summary; the hourly `retry` job of
  `claude_issue_triage.yml` starts refused issue fixes again (`CLAUDE_RETRY_BATCH`
  per hour, `CLAUDE_RETRY=false` turns it off), and a fix run that stopped on a GitHub
  API or runner error in a step before the model (#3161) at most 3 times, each at least
  6 hours after its last failure, and the steward neither counts
  failed review or fix runs as rounds nor starts one within 50 minutes of a
  failure (a failed fix run older than the head commit does not count, as it pushed before it failed, #4443), nor a review within 50 minutes of one that recorded no verdict on
  the same head (`BOT_PR_MAX_EMPTY_REVIEWS`, default 8, such reviews hand the
  PR over). A review posts its summary from `.review-context/summary.md`, and
  a step after it posts that file when the review's own `gh pr comment` did
  not, so a refused command no longer loses the verdict.
- `claude_auto_merge.yml` — merges green, non-draft PRs by write-access human
  authors that touch no release-critical path. It also merges the issue bot's
  PRs (`claude/` branches) with no human interaction, but only tested ones and never because
  time passed: once every build check is green, `claude-review` is a success, no open thread by a
  person or change request stands, and a trusted tester (the repository's owner, members,
  collaborators and the logins in the `TRUSTED_TESTERS` repository variable) has tried the head in
  Archicad. For a PR that adds or changes a check in `archicad-addon/Test/checks/` or changes
  `archicad-addon/Sources/` (both get `needs-test`; the runners run its own and its related checks)
  that is an `archicad-test/AC<version>` success that `archicad_test_status.yml` marks
  `, trusted tester`, once that tester's runner has posted the last Archicad version of its pass (its result
  line ends `(5 of 5 versions)`, the status says `version 5 of 5`; while a tester's results say `2 of 5` it
  waits for that tester's last, at most `BOT_TEST_LAST_VERSION_HOURS`, default 6, as each version of a combined
  build takes about 40 minutes), and for a runner that does not say it at least `BOT_TEST_SETTLE_MINUTES`
  (default 10) after the first pass, as the runner posts its versions one after the other and a failure
  among them blocks (#3783 merged on AC27's pass while AC25 and AC26 failed; `archicad_test_status.yml`
  starts auto-merge then), except a fix of an open `test-blocker` issue (the issue its `claude/issue-<n>-`
  branch names), merged on its first trusted pass on a version the issue fails on (read as the runner reads
  them), as what fails on `main` holds every other pull request's test; for one labelled `needs-try` or changing
  `builtin-scripts/`, a trusted tester's `tapir-try: … WORKS` comment for the head (read from the
  comments, picked up by the next run); a PR that is both needs both. Anyone can post a result, so
  anyone else's pass counts for nothing, and anyone's failure, or `tapir-try: … PROBLEM`, blocks, except a
  failure in another language's Archicad (*Testing the Add-On*). Only a pass or try in the international
  Archicad counts (`PASS 5/5 INT, …`): one in another language's Archicad, or one that names no language,
  neither merges nor counts, and a failure there is listed in the log, informative only. The one exception is a
  fix of an open `test-blocker` issue that fails only in another language's Archicad, as the runners test it only
  there: a trusted pass in an Archicad the issue names (`archicad-test/AC26-GER`) merges it (`language_pass` in
  `auto_merge.sh`, which reads the title and the body's first line of text). Not when the issue names INT or a version
  without its language, and not when a result in an Archicad it names failed, "informative only" included, as that
  cannot tell whether the fix works: a person merges those. A bot PR that
  changes the expectations of a check `main` already has (`tools/check_guardrails.py --any-change` on each
  such file: a row changed or removed, a new `expectAny` or gate, a removed step) is never merged by it,
  the PR Smasher and a release fix included: a person merges it (*Checks: never weaken to pass*). It labels
  that PR `check-change-review` and says what it found in a comment, once per head commit (not on a dry run),
  and takes the label off once a later head changes no existing check's expectations.
  A PR that changes only `docs/`, `branding/`, `archicad-addon/Examples/` and `*.md` is merged
  `BOT_AUTO_MERGE_DELAY_HOURS` (default 72) after its review passed, as nothing in it runs in
  Archicad. Any other bot PR no tester can run (a Grasshopper component, a marketplace script, a
  new Archicad version) is merged by a person.
  `BOT_AUTO_MERGE=false` turns that off. There is no daily limit on bot merges (`BOT_AUTO_MERGE_MAX_PER_DAY`,
  added on 10 Dec 2026, was taken out on 15 Dec). A person's PR labelled `needs-test` or `needs-try` is merged
  the same way, whoever wrote it: builds green, `claude-review` a success, no failed test or problem,
  a trusted tester's pass of the head (its last version) for `needs-test` and a try that works for
  `needs-try` (its labels alone say which), no open thread or change request by a person, and no
  release critical path. An author without write access needs the label set by a person with write
  access, and their later pushes merge the same way without a person looking again; a labelled PR of
  a person with write access waits for its tests too, while an unlabelled one merges on green builds
  as before. A `do-not-merge` or `needs-maintainer`
  label holds any PR, a person's as well as the bot's.
  Every run reads all open pull requests in one GraphQL query per 25 (draft, labels, author,
  and the latest result of every check and status on the head), a few points of GraphQL's limit
  however many are open, and spends further calls only on those that pass these gates; so every
  run looks at every open pull request, and one whose own run was missed is merged by the next.
  Reading each pull request with calls of its own after every build used up the `GITHUB_TOKEN`
  API limit all workflows share (5 Dec 2026). A dispatch with `dry_run` only says what it would merge;
  one with `pr_smasher` (the PR Smasher: "Run workflow" by a person, e.g. before a release; its run is
  named "PR Smasher") merges the ready bot PRs also untested in Archicad, the person's decision, every
  other gate (labels, drafts, builds, review, failed tests and problems found by hand, people,
  critical paths) kept,
  and none of the numbers in its `leave_out` input. Every run's summary lists every open pull request
  (ready ones first, the others with why not), so a person runs it with `dry_run` first to see the list.
  The pass is `.github/scripts/auto_merge.sh`, the table `.github/scripts/auto_merge_summary.py`.
  This is a deliberate maintainer decision to minimize human maintenance.
  A bot PR that fixes a `release-failure` issue (the Actions bot's open issue with
  that label, whose body starts with `<!-- release-failure: <version> run=<id> -->`
  naming a weekly release run that failed while the issue was opened, for the version
  `main` still carries; the PR on the issue's `claude/issue-<n>-` branch with
  `Fixes #<n>`) needs no test in Archicad (its green build is the fix), and its merge starts `weekly_release.yml`;
  `claude_pr_review.yml` starts auto-merge when it records a passing verdict, so the
  merge follows the review at once (not while a person has disabled the workflow: its `verdict` job then
  only notes it and stays green).
- `test_bundle.yml` — the combined test build, so testers do not test every pull request on its own: twice a
  day, by hand and by the steward's sweep when its last run started more than 13 hours ago (GitHub drops
  scheduled runs) or, at most once per `TEST_BUNDLE_REMAKE_MINUTES` (default 60), when a pull request labelled
  `needs-test` with a green build and no failed test has a head it neither holds nor left out (the runners hold
  such a head for the next combined build), it merges every open, non-draft pull request of this repository labelled `needs-test`
  (oldest first; left out: a failed `archicad-test/*` status on its head, Archicad stopping (a crash, or no
  answer) in one of its own check files in a recent combined build that held the same head, read from trusted
  testers' results by `tools/bundle_stops.py` and the `#<number> <head sha>` lines of that build's commit
  message, no green add-on build, a change under `.github/`, a conflict with those before it, more than
  `TEST_BUNDLE_MAX`, default 40) into `main`,
  pushes the result as one commit with `main` as its only parent to the `test-bundle` branch, keeps one
  pull request open for it (*Combined test build*, labelled `needs-test` and `do-not-merge`, its body a
  `<!-- test-bundle: {...} -->` manifest naming its commit, members and left-out ones), vouches for that
  manifest with the commit status `test-bundle` naming its SHA-256 (only jobs without a model hold
  `statuses: write`, so a list a model run wrote is not trusted) and dispatches the build check on it;
  without members it closes that pull request. The community test runner tests it first, in one Archicad
  session per version, and posts on each member labelled `needs-test` at the listed head whose own rows
  all passed those rows as a result for its head (`test_bundle` in the runner), as soon as that member's
  checks have run (one member's after the other, the fewest first) and with the member's own place among
  the versions it is tested on, so `archicad_test_status.yml` and auto-merge work as for a test of its own;
  a member the tester already has a result for on that version is not tested again in a remade build, and
  after a crash the runner starts Archicad again for the checks after it (`run_installed`, at most three
  times a test); members wait for it, and what it
  left out or did not pass is tested alone, so a failure is always one of the member's own build. The
  review skips it. It also keeps one issue open, labelled `test-baseline`, on which the runners post
  their results of `main` itself (`test_baseline` in the runner: the newest build of `main` with every
  check, before the pull requests, at most once per build and per 20 hours and Archicad version); the
  review reads it to tell a failure `main` has too from one of the change, and the issue bot's `reply`
  job ignores `tapir-test:` comments. The runner tests a pull request that fixes an open `test-blocker`
  issue before the others. No model; `TEST_BUNDLE=false` turns it off.
- `baseline_failure_issues.yml` — turns what fails on `main` itself into work, most often after a new
  Archicad version, when the add-on builds for it but something behaves differently there. On every
  `tapir-test:` result posted on the `test-baseline` issue (and daily, and by hand),
  `tools/baseline_failures.py` reads trusted testers' results (as `archicad_test_status.yml` counts them),
  each tester's latest per Archicad version and language from the last three days, and for each check file
  that fails there, confirmed by that tester's result before or by another tester's, and that no open
  `test-blocker` issue names, opens a `test-blocker` issue (at most `BASELINE_ISSUES_MAX`, default 3, per
  run) with the failing rows and where it passes, and starts the issue bot on it; a check that fails only in other
  languages' Archicad than INT, with no pass in that language on another version, gets a `language-only` issue
  instead, which a person takes, not the issue bot (#4003: left to the bots such checks were weakened or gated):
  make the check universal (*Checks: never weaken to pass*) or fix the command for that language's users. The
  bot is told to fix the command, or the
  check when it relies on what that version or language lacks (never by weakening it: *Checks: never
  weaken to pass*), or say what
  Archicad refuses. The label puts its fix first in the runners' queue, and the review finds it when a pull
  request's test fails the same way. After such an issue is closed, only results posted after the close
  count for that check. It also closes its own open issues whose check passes on `main` again (`--resolved`:
  since the issue was opened, every version and language it names has a pass, each tester's latest result
  that can tell passes there, two results pass in all and none fails it elsewhere), as a fix merged for
  another issue often makes one pass before its own pull request is merged. No model; it checks out only the script from `main`; `BASELINE_ISSUES=false`
  turns it off.
- `try_again_notice.yml` — after the add-on build check of a new head succeeds (`workflow_run`), hourly
  and by hand: on every open, non-draft pull request labelled `needs-try` that someone tried, when no
  `tapir-try:` result names its head and that head has a successful build, posts one comment per
  commit (`<!-- try-again: <sha7> -->`) mentioning the people who tried it (at most five) and asking for
  a new try, as auto-merge counts a try only for the head. Tests need none: an automatic pass of the
  runner tests every new head labelled `needs-test`. No checkout, no model;
  `TRY_AGAIN_NOTICE=false` turns it off.
- `schema_refinement.yml` — manually validate a reviewed draft against current main,
  then mark ready and merge: `gh workflow run schema_refinement.yml --ref main -f pr=123 -f merge=true`.
  The check-only mode reports stale Grasshopper `InputOptions.json` without pushing.
  With `merge=true`, the action can refresh that file on a same-repository `schema/` draft.
  It generates from the proposed merge, includes current main in the refreshed commit,
  and requires all three builds to pass on that exact head before merging.
  If main brings workflow changes, the push uses STEWARD_MERGE_TOKEN and waits
  for automatic PR builds. Without that secret, update the draft from main first.
  Otherwise GITHUB_TOKEN pushes the change and the action dispatches the builds.
  The queue allows a failed generate_docs job to reach validation only when the
  job log confirms the stale table assertion was the sole test failure and other
  checks passed. Missing logs or unrelated failures block dispatch.
  Forks and other branches must regenerate the resource themselves. Keep dependent
  drafts out of the queue until they target main.
  For an approved list, preview `python tools/queue_schema_refinements.py 123 456`;
  add `--merge` to run sequentially. Use one queue at a time; see `--help` for options.
  Results appear in PR comments and the `schema-report` download.
- `cancel_closed_pr_builds.yml` — when a pull request of this repository is merged or closed, cancels the build
  checks still queued or running on its branch, whatever started them (`.github/scripts/cancel_pr_builds.sh`, #4445);
  never on `main`, a fork's branch, a commit pushed after the close or a branch another open pull request uses.
  `auto_merge.sh` runs the same script, as a merge with `GITHUB_TOKEN` starts no workflow. No model.
- `delete_merged_branches.yml` — deletes the head branch of every merged pull
  request of this repository, however it was merged, when its tip is still the
  merged head and no open pull request uses it; run by hand (dry run by default)
  it sweeps the leftovers. `KEEP` in it lists the branches without a pull
  request that must stay (`api-coverage`, `site-data`, `demo-files`, image branches).
- `discord_issue_bot.yml` — files GitHub issues from bug reports and feature
  requests in the project's Discord channels, then dispatches
  `claude_issue_triage.yml` for each (issues created with `GITHUB_TOKEN` trigger
  no workflow on their own; see
  [tools/discord-issue-bot/README.md](tools/discord-issue-bot/README.md)). It is
  scheduled at :13 and :43, off the full and half hour that GitHub drops most.
  `/triage` in Discord starts it on demand through the Worker in
  [tools/discord-issue-bot/triage-command/](tools/discord-issue-bot/triage-command/README.md),
  and *File as issue* in a message's Apps menu (same Worker, same people) files that one message
  (the `picked_*` inputs), only in a watched channel or a public thread of one, as its text goes into a
  public issue: whatever the classifier thinks of it, as a person picked it, leaving the
  👀 checkpoint and the daily cap alone, in a concurrency group of its own.
- `api_coverage.yml` — keeps the Archicad API coverage checklist current: every
  six hours (which picks up the changes of `main`, pull requests and issues), on a
  release and by hand, it runs
  `tools/generate_api_coverage.py` over the DevKits in `devkits.json` (C functions with
  their older names and AC25/26 command ids, and the C++ `ACAPI::`/`IFCAPI::` API)
  and marks each item used on `main`, merged but not released, in an open PR,
  claimed by an open issue (the "Archicad API request" issue form), open, skipped
  or not applicable. It publishes `api-coverage.json`/`.md` to the `api-coverage`
  branch (never to `main`), read by `docs/api-coverage/index.html`, with the
  README's badge (`api-coverage-badge.json`, a shields.io endpoint) and summary
  image (`api-coverage.svg`, `api-coverage-dark.svg`), so the README never needs
  an edit when the coverage changes; it also writes the
  summary into the issue numbered in the `API_COVERAGE_ISSUE` repository variable
  when set; `API_COVERAGE=false` turns it off. It never runs on pull request
  events (its check would only keep pull requests from showing green), and it
  must never check out or run pull request code. Maintainers mark items skipped,
  with a reason, in the `skip` section of `tools/api_coverage_rules.json`; the
  `notApplicable` section lists what cannot be a JSON command. Its groups and
  patterns are broad, so the `applicable` section names, each with its verdict,
  the items they would rule out that a script or a Grasshopper definition could
  use (the audit in #2237); an item Tapir already calls counts as used whatever
  a rule says. Check an item there before calling it not applicable. The same run
  writes the Grasshopper coverage (`tools/generate_gh_coverage.py`): which Tapir
  commands a Grasshopper component calls (sent with `ToAddOn`; a same-named
  official command sent with `ToArchicad` does not count) and whether the
  components name every parameter of the command's input schema, cover the
  rest through a JSON input, or miss some. It publishes `gh-coverage.*` to the
  same branch, read by `docs/gh-coverage/index.html`; commands that need no
  component go in `tools/gh_coverage_rules.json`. It also writes the field coverage
  (`tools/generate_field_coverage.py`, #2883): every field of every element struct, from
  `archicad-addon/Sources/ElementFieldTable.cpp` (the newest version that table has), and
  whether code outside the generic field commands writes it or reads it by name (so a
  command most likely has a key of its own for it), or a script reaches it only through
  `GetElementFields` / `SetElementFields`. It is a static estimate from the code, published
  as `field-coverage.*` to the same branch, read by `docs/field-coverage/index.html`, with the README's
  badge (`field-coverage-badge.json`) and summary image (`field-coverage.svg`, `field-coverage-dark.svg`).
  Fields that need no key of their own (the position of one placed sub-element, a count
  Archicad computes, a link to another element) are ruled out, each with a reason and its
  DevKit evidence, in `tools/field_coverage_rules/` (one file per family of types); the share of fields with a key
  leaves them and the read-only fields out. A rule never outranks a key: a field code names
  counts as having one, and the generator warns about a rule that matches nothing. Never add
  a rule for a setting a user makes, only to raise the number. A field Archicad provably keeps no value of goes in
  a `refused` list there, naming its row of `docs/limits/index.html` and the check file and row that assert the
  refusal, which the generator finds or stops with an error; it counts as "refused (proven)", its own number,
  never as a key. When
  `archicad-addon/Test/FieldAudit/results/field-round-trip.json` is in the repository (a person's run of the
  field round trip audit on a live Archicad, #3227), the generator joins its results to the fields
  (`measured`: through the type's own command and through `SetElementFields`), and the page and summary show
  the share of the measured fields that took effect, never of all fields; commit a new run of the audit there
  to update it.
- `grasshopper_coverage_issues.yml` — weekly, when the weekly release's run succeeds (`workflow_run`;
  a dispatch also starts it): when no issue labelled `grasshopper-coverage` is open, opens up to six
  for the commands the Grasshopper coverage (`gh-coverage.json` on the `api-coverage` branch) lists as
  open, each of at most `GRASSHOPPER_COVERAGE_BATCH` (default 8) commands in the coverage's order, and
  starts the issue bot on each, which writes their components with `tools/new_gh_component.py`, draws the
  icons and opens one pull request per issue (`Fixes`), so they have the week to get into the next release
  (a Grasshopper pull request has no check a tester can run, so a person merges it, which a run just
  before the release would leave no time for). While one of its issues is open, no new ones open, so an
  issue the bot could not finish holds the next ones until a person looks; the next run also closes an
  open one once each of its commands has a component on `main`. No checkout, no model of its own;
  `GRASSHOPPER_COVERAGE_ISSUES=false` turns it off. The issue bot's `fix` job and the steward's
  `fix` job run the scaffolder from the workflow's own commit, like `move_functions.py`, with
  `resvg_py` installed by hash from `tools/requirements-icons.txt` before the model starts.
- `field_coverage_issues.yml` — works through the field coverage's generic-only fields, a few issues
  at a time. While fewer than `FIELD_COVERAGE_PARALLEL` (default 1, since the 7-9 Dec 2026 audit of the bots' merges; the model's run limit, not the testers, sets it) issues labelled `field-coverage` are
  busy (the bots still work on them: no pull request opened yet, or it is still built, reviewed or fixed; an issue
  whose pull request only waits for a test or a person does not count, so issues waiting for the testers never stop the
  loop), and while the pull requests waiting for a test, with one for each busy issue, fit in
  `FIELD_COVERAGE_TEST_BUILDS` (default 3) combined test builds of `TEST_BUNDLE_MAX` (default 40) each,
  `tools/field_coverage_issue.py` picks the next fields for one pull request (the element type with the most first,
  whole types up to `FIELD_COVERAGE_BATCH` fields, default 15, small types sharing the issue, a larger type giving
  its first fields and the rest to the next issues; an issue of fewer than a third of that waits
  while the open issues' families hold other fields back, as each costs a whole round of the bots and a
  test (#3772, #3773); never a type of a family an issue the bots still work on holds (railings, stairs and
  curtain walls with their parts, and the other `FAMILIES` of the script), so two issues' pull requests are not written
  side by side, and of an issue whose pull request only waits for a test or a person only the types of its fields
  still without a key, as one stuck pull request of #3669 held all 337 railing fields back; fields the field round trip audit measured as
  refused by `SetElementFields` left out), opens an issue that asks for a key of their own in the type's
  commands with a check that writes and reads each back, and starts the issue bot on it. Its pull
  requests change `archicad-addon/Sources/` and add checks, so the steward labels them `needs-test`,
  testers' runners test them and auto-merge merges them. An issue is closed once its pull requests are
  merged or closed and the coverage was made from a `main` with
  every merge (the head of the latest successful API coverage run), or when no pull request was opened
  for it in two days; the fields still without a key go into its body
  (`<!-- field-coverage-left: ... -->`) and a comment for a person, and later issues skip them. An issue
  its pull request closed (`Fixes #n`) gets that list too. It runs
  after a merge on a `claude/issue-` branch (`pull_request_target` for a person's, a dispatch from
  `.github/scripts/auto_merge.sh` for auto-merge's), after every API coverage run (its own through `api_coverage.yml`'s `follow`
  job, for the same reason), and by hand; when an
  issue only waits for a coverage of its merges, it starts the API coverage run itself (only when the
  last one started before the merge, and none is on its way), so the next issue follows a merge within
  minutes. No model; it checks out only the script from `main`; `FIELD_COVERAGE_ISSUES=false` turns it off.
- `api_coverage_issues.yml` — works through the Archicad API items no command calls yet, the API
  coverage's open items (most come with a new Archicad version, whose DevKit `archicad_devkit_update.yml`
  adds), the way `field_coverage_issues.yml` works through fields. While fewer than
  `API_COVERAGE_PARALLEL` (default 1) issues labelled `api-coverage` are open, `tools/api_coverage_issue.py`
  picks the next open items for one pull request (by header, the header with the most first, whole headers up
  to `API_COVERAGE_BATCH`, default 8, items, a larger header giving its first items and the rest to the next
  issues; items an earlier issue left and the headers an open issue works on left out),
  opens an issue that asks to put each where a script looks for it (a field of the command that reads the
  thing, an optional parameter of the one that writes it, or a new command) with a check that proves it,
  and an item no command can use left out with the reason on the issue, and starts the issue bot on it. Its
  pull requests change `archicad-addon/Sources/`, so they get `needs-test` and go the way of the field ones.
  An issue is closed once Tapir uses every item it names on `main`, or once its pull requests are merged or
  closed and the coverage run started after the last merge, or when no pull request was opened for it in two days;
  the items still unused go into its body (`<!-- api-coverage-left: ... -->`) and a comment for a person,
  who uses them or marks them in `tools/api_coverage_rules.json`, and later issues skip them. It runs when
  `field_coverage_issues.yml` does (after every API coverage run, after a merge on a `claude/issue-` branch,
  by hand) and starts the API coverage run the same way. No model; it checks out only the script from
  `main`; `API_COVERAGE_ISSUES=false` turns it off.
- `site_data.yml` — daily, by hand and on pushes to `main` that change
  `marketplace/`, `tools/check_marketplace.py` or `tools/generate_catalogue.py`:
  `tools/generate_community_data.py` counts,
  per month, the commits of `main`, the issues opened and pull requests merged, and
  the Discord messages and members of the project's server (only counts, never the
  text of a message), plus the totals and top contributors (commit authors and
  the people in `Co-authored-by` trailers, bots and AI assistants left out, each
  person once whatever names and addresses they used), and publishes
  `community.json` to the `site-data` branch (never to `main`), read by
  `docs/community/community.js` (the Momentum figures and the growth chart). Each top contributor also
  gets a profile, opened from their name on the page, in lines a CV could carry: the month of their first
  commit and the releases that shipped their work, the JSON commands (with their areas) and Grasshopper
  components there today that their commits added ("built" when they wrote the commit, "asked for" when the
  issue bot wrote it for their issue: never credit a person with what a bot wrote; what a merged pull request
  brought is its opener's, also when an assistant such as Claude Code wrote its commits), their merged pull
  requests and the largest by lines added to what users get, the share of their commits an AI assistant wrote
  or co-wrote (by its author or `Co-authored-by:` trailer), the marketplace scripts they shared, their tests
  and reports, their `Release-highlight:` lines and the parts of the repository they worked in. Much of Tapir is
  written with AI assistants, so a profile says what a person brought, never that they are a programmer (no
  "built in C++"). A small symbol after each name, explained by a key under the list, gives their role:
  maintainer (write access to the repository, its `collaborators/<login>/permission` admin, maintain or
  write; GitHub's `author_association` only when that cannot be read, as the workflow's token sees a private
  organisation member as CONTRIBUTOR; "Maintainer since" in the profile is the month of the first
  "Merge pull request" commit they made), contributor (a commit or merged pull request credits them) or member
  (they reported or tested). Above those come up to three lines the person wrote, in `docs/community/profiles.json` (read by the
  page itself, so a merge shows them at once; `tools/check_site_lists.py` checks its form): a pull request
  changes only its own author's login there, which the review checks. It reads only what
  changed since the last run, from `community-state.json` next to it (the counts so far, the issues
  and pull requests, how far each Discord channel was read; Discord authors and commit addresses
  only as hashes), and everything again every 28 days, without that file, or when run by hand with
  "Read everything again". The
  Discord bot token is `DISCORD_STATS_TOKEN`, else `DISCORD_BOT_TOKEN`; members per
  month need the bot's Server Members Intent, and without a token only the public
  invite's member count is read. Every run also writes `catalogue.json` (the
  marketplace scripts, read by `docs/scripts/scripts.js` and the site's live
  script count) to the same branch with `tools/generate_catalogue.py`, which needs
  the full history for each version's commit, URL and SHA-256; a push run writes
  only that (and `TapirTestRunner.zip`, below) and leaves `community.json` as it is. The daily and
  manual runs then read jsDelivr's daily hits of each version's entry file
  (`tools/generate_script_downloads.py`) into `script-downloads.json` on the same branch, kept day by day
  as jsDelivr keeps only a rolling window, and every run adds the totals to `catalogue.json` as each
  script's `downloads`; an answer it does not expect keeps the counts read before. Every run then asks
  GitHub which of the people Tapir credits (the top contributors, the marketplace authors and the About
  page's list) have a public GitHub Sponsors page (`tools/generate_sponsors.py`): `sponsors.json`, read by
  the Community page ("Support the people behind Tapir" and the profiles), and `"sponsors": true` on the
  author in `catalogue.json`, which the script's page and the Script Manager turn into a link. Nobody keeps a
  list by hand, it reads no amount or sponsor, and a failed call keeps the people read before. Every run also
  writes `next-release.json` with `tools/release_notes.py --json` (after regenerating the command reference
  in a throwaway worktree, so new commands count), for the Roadmap page's "Coming on Monday". Every run also
  writes `TapirTestRunner.zip` with `tools/package_test_runner.py`: the files of
  `tools/community-test-runner/` without its tests, plus a `VERSION` file (the date and commit of the
  runner's last change, which the runner shows and names under each result), the download the
  testers' guide (`docs/test/`) links to; it is the same bytes for the same files, and it is never attached to a release (the
  releases are what Windows and virus scanners judge Tapir by). Pushes to `main` that change the
  runner start it too. Daily and by hand it also writes
  `user-map.json` with `tools/generate_user_map.py`: the towns people name on Discord
  (the /where slash command of tools/discord-where/, answers to the location question in #welcome-and-rules, and "I'm from ..." anywhere),
  placed with OpenStreetMap's Nominatim and counted per town, never a name or a message,
  read by `docs/community/user-map.js` (the map); it needs the bot's Message Content
  Intent, and `tools/user_map_overrides.json` corrects a message it misreads. Like the community count
  it reads only the messages since the last run, from `user-map-state.json` next to it (people only as
  hashes), and everything again every 28 days, without that file, when the script or the overrides
  changed, or by hand with "Read everything again". Every hour (started at :41 by the Cron Trigger of
  the `/triage` Worker in `tools/discord-issue-bot/triage-command/`, a dispatch with `downloads_only`,
  as GitHub drops or delays most scheduled runs when it is busy; a second schedule of its own stays as
  a fallback; neither touches the community count or the map, which stay daily) and by hand it also
  writes `downloads.json` with `tools/generate_download_data.py`: every published release's time of
  publication and downloads per file, and `history`, a snapshot a day (set by the day's first run) of the totals per kind of file (the file name without
  version and extension; the versioned installers apart, as only the release page links them),
  carried over from the previous file and never cut, because GitHub keeps only a running total per
  file and these snapshots are the only record of when downloads happened; read by
  `docs/downloads/downloads.js` (the Downloads page). Daily and by hand it also writes `traffic.json`
  with `tools/generate_traffic_data.py`: the repository's traffic as GitHub's Insights > Traffic shows
  it (views and unique visitors per day, clones, the top referring sites and pages; GitHub's totals,
  never a visitor), which GitHub forgets after 14 days, so the days are kept and never cut, with one
  snapshot a day of the referrers and pages. It needs the `TRAFFIC_TOKEN` secret, a fine-grained token
  with "Administration: Read-only" on the repository, as the workflow's own token cannot read
  traffic; without it the step only says so. GitHub Pages keeps no statistics of the website itself,
  and the site loads nothing that would count its visitors. Its runs never cancel each
  other. It never runs on pull request events and never checks out pull request
  code; `SITE_DATA=false` turns it off.

## Installation (end users)

- **Add-On (recommended):** download and run the Tapir Installer
  (`TapirInstaller_Win.exe` / `TapirInstaller_Mac.zip`) from
  [Releases](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest);
  it detects the installed Archicad versions and installs the matching Add-On
  into their `Add-Ons` folders (source: [archicad-addon/Installer/](archicad-addon/Installer/)).
  The Add-On's auto-update runs the same installer in update mode (`--addOnFile`),
  which replaces exactly the running add-on.
- **Add-On (manual):** download the matching `TapirAddOn_AC<version>_<Win|Mac>` file from
  [Releases](https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest),
  then in Archicad: *Options > Add-On Manager > Edit List of Available Add-Ons > Add*,
  browse to the file, OK.
- **Grasshopper plugin:** install the **tapir** package from the Rhino Package Manager.

## Conventions & tips for changes

- Match the surrounding C++ style (Graphisoft/GS naming: `GS::`, `API_`, spaces before
  parentheses in calls, etc.). Prefer the existing `CommandBase` helpers over reimplementing.
- Keep command input/response schemas, the C++ implementation, the registered
  description in `AddOnMain.cpp`, and a Python example consistent when adding features.
- Some commands are version-gated (e.g. Design Options "Available from Archicad 29");
  guard version-specific API usage with the appropriate `ServerMainVers_*` / `AC_VERSION`
  checks as done elsewhere.
- Cross-platform: code must compile on both Windows and macOS; resources are compiled
  via `Tools/CompileResources.py`.
- **A text or dialog item added to `archicad-addon/Sources/RINT/AddOn.grc` gets the same entry in
  every other `R<code>/AddOn.grc`** (a translation: the English text until it is translated), at the
  same place, with the same placeholders and dialog item types; otherwise
  `tools/tests/test_localized_resources.py` fails. See
  [archicad-addon/Sources/LOCALIZATION.md](archicad-addon/Sources/LOCALIZATION.md).
- A file a tool writes (never by hand) is listed in [.gitattributes](.gitattributes) as
  `linguist-generated`, so GitHub collapses it in pull request diffs and leaves it out of the
  language statistics. Add a new generator's output there.
- **Never commit or push what a workflow generates on its own schedule.** The weekly release writes
  the command reference (`docs/archicad-addon/`), the Grasshopper component reference
  (`docs/grasshopper-components/`), the Scripts page's plain list of scripts and the copies for AI
  assistants (`llms.txt`, `llms-full.txt`, `commands.json`/`.md`, `docs/commands/`, each page's
  `index.md`, `sitemap.xml`, `robots.txt`); `language_pages.yml` writes the pages in each language
  (`docs/<language>/`); `site_data.yml` and `api_coverage.yml` write the
  `site-data` and `api-coverage` branches. Running their generators to look at the result is fine;
  then put the files back (`git checkout -- <files>`, and `git clean` for new ones) before committing.
  A change to a generator goes in without its output, which the next scheduled run writes, and
  "the generated files are out of date" is no reason for a pull request.
- A change to a website page or stylesheet under `docs/` follows
  [branding/WEBSITE_STYLE.md](branding/WEBSITE_STYLE.md): the look and modes every page must keep
  working, the colour, type and spacing scales, the page structure, the components, numbering,
  wording and its checklist. A change that removes an item of its "Known inconsistencies" list
  strikes it from that list.
- A hand-written page under `docs/` only stays current when the pull request that changes what it
  describes updates it too (the generated references follow at the weekly release). Do it in the
  same pull request: a new or removed command, component or feature that a page lists, links or
  describes. `tools/check_site_lists.py` checks what a script can compare (the Grasshopper guide's
  tool components, links to commands and components); the rest is the author's and the review's.
- A website script that reads a file of the repository (raw.githubusercontent.com: the `site-data` and
  `api-coverage` branches, `main`, a commit) reads it with `window.TapirData.read (url, type)` of
  `docs/assets/site.js`, which also reads jsDelivr's copy when GitHub has not answered within three
  seconds or failed, as some visitors' networks reach GitHub's raw files very slowly; a page's inline
  script waits for `DOMContentLoaded` first, by when the deferred `site.js` has run. jsDelivr keeps a
  branch's file for up to 12 hours, so the workflows that publish a data branch (`site_data.yml`,
  `api_coverage.yml`) refresh its copy of every file they pushed with `.github/scripts/purge_jsdelivr.sh`;
  a new workflow that publishes data the site reads does the same.
- **Less code, no freeze (#3214).** The add-on is being made smaller while fixes keep merging:
  - New and changed code reuses what exists: the `CommandBase` helpers, the shared element loops
    (`ExecuteCreateWithElements` / `ExecuteModifyWithResults`) and one apply function per element
    type shared by its Create and Modify commands (`ApplyWallDetails`). A copied helper or a new
    hand-written loop over `elements` is a review finding, blocking on a bot pull request.
  - A refactor part moves or rewrites only definitions no open pull request changes:
    `gh pr diff <n> | python3 -I tools/move_functions.py touched -` lists them for each open pull
    request. Definitions move with `python3 -I tools/move_functions.py move <src> <dest> <names>`,
    verbatim (with their comment and `#if` lines), never retyped; heed its warnings about
    file-local helpers. New files go under `archicad-addon/Sources/` (CMake collects it
    recursively). A part's body says `Part <k> of <N> of #3214` and gives the lines removed, and
    the build check fails it if a schema changes.
  - When `main` moved a definition an open pull request changes, take `main`'s side of the
    conflict and carry the change along with `gh pr diff <n> | python3 -I tools/move_functions.py
    port -` (the steward does this for bot pull requests). The bots run copies of these scripts
    taken from the workflow's own commit (`$RUNNER_TEMP/tapir-tools/`), never the working tree's.
- When a bot or a person finds that the DevKit has no function for something people ask
  for, add a row to the limits page ("What the Archicad API can't do") in the same pull request:
  a new file `docs/limits/rows/<NN>-<area>/<NNNN>-<slug>.json` with what people want, the status,
  what to do instead (both in English and the 7 languages of the site), the evidence (headers,
  function names and the Archicad versions checked in `archicad-addon/Build/DevKits/`) and the
  issue; the format is in [tools/generate_limits_page.py](tools/generate_limits_page.py). Its number
  places it among the area's rows (by file name, so a row's place never depends on which pull request
  merged first). Then run `python tools/generate_limits_page.py`, which writes the table of
  [docs/limits/index.html](docs/limits/index.html) and the rows part of each
  `docs/assets/i18n/<lang>/limits.js`, and commit them with the row; never edit those parts by hand
  (the tools tests fail when they are out of date). Two pull requests with rows in different places
  touch different lines; when they conflict in the generated lines, take either side and run the
  generator again. Only rows checked in the headers. Never
  hand-edit `index.md`, `llms.txt`, `llms-full.txt` or `sitemap.xml`; the weekly release runs
  `python tools/generate_llm_files.py` to update them, and the `guardrails` job fails a PR that changes
  `docs/llms-full.txt`, `docs/commands/**` or `docs/limits/index.md`.

## Documentation & links

- Add-On JSON command reference: <https://archicad-api.com/archicad-addon/>
- Archicad API coverage checklist: <https://archicad-api.com/api-coverage/>
  (data on the `api-coverage` branch, generated by `.github/workflows/api_coverage.yml`)
- Grasshopper coverage of the Tapir commands: <https://archicad-api.com/gh-coverage/>
  (same branch and workflow)
- Field coverage of the element types: <https://archicad-api.com/field-coverage/>
  (same branch and workflow)
- For AI assistants: <https://archicad-api.com/llms.txt> (the index), `llms-full.txt`
  (everything in one file) and `commands.json` (every command, machine-readable: an index,
  with one file per command group under `docs/commands/`)
- Developer docs (wiki): <https://github.com/ENZYME-APD/tapir-archicad-automation/wiki>
- Add-On development guide: <https://github.com/ENZYME-APD/tapir-archicad-automation/wiki/Archicad-Add-On-Development>
- Roadmap: <https://github.com/orgs/ENZYME-APD/projects/4/views/1>
- Community: Discord (badge/link in [README.md](README.md))
