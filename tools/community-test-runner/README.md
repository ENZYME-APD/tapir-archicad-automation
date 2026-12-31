# Tapir community test runner

Tests open pull requests on real Archicad, on the tester's own machine, and posts the result on
the pull request. It needs Archicad, Python 3.10+ and a GitHub account. No Claude subscription:
the checks are plain JSON, run against the Tapir API. Claude Code can drive it too, cheaply
(see [For Claude Code](#for-claude-code)).

**New to this? Read the guide on the website, [Help test Tapir](https://archicad-api.com/test/)**: a step-by-step guide without the command line
(install Python, download, double-click `Start Tapir Test Runner.bat`, or `Start Tapir Test Runner.command` on macOS).

## Quick start

```
python tapir_test_runner.py setup
python tapir_test_runner.py gui
```

`setup` asks a few questions and changes nothing in Program Files (or Applications on macOS):

- finds every installed Archicad and its stock template (Archicad opens a template as a new,
  untitled project, which is where checks run), and shows which Tapir each one loads now;
- asks which versions to test;
- opens GitHub's page for a token (classic, only the `public_repo` scope), checks the token you
  paste and keeps it in Windows Credential Manager (the login keychain on macOS), so no environment
  variable is needed;
- suggests trusting your own fork, so your own pull requests are tested too;
- writes the configuration to `%LOCALAPPDATA%\TapirRunner\runner.json` (`~/.local/share/TapirRunner/runner.json`
  on macOS);
- optionally opens the runner's window at every logon (Windows), and installs the Claude Code skill.

Run `setup` again at any time to change the answers. `setup --yes` asks nothing.

**One version in two languages** (#4003): with Archicad 30 GER and Archicad 30 INT on one computer (folders
`Archicad 30 GER` and `Archicad 30 INT`, or programs whose names end in the language), `setup` lists both as
`30 INT` and `30 GER`, and writes each with its `"language"`. Each gets its own add-on list, its own result and its own commit
status (`archicad-test/AC30-GER`), and the INT one is tested first. `--ac 30` tests both, `--ac "30 INT"` one.
A version installed once keeps no `"language"`, as before.

**New or not.** The runner keeps the failing rows of its last test of `main` in each Archicad (version and
language). A pull request's result there lists its failures in two parts, *New with this change* and *Fails
on main too in Archicad 30 GER: not this change*, and its first line says how many are new
(`... tapir 2.2.1 new 2 (1 of 2 versions)`). In another language's Archicad a failure with new rows counts
like any failure; one with none is information only.

The window lists the open pull requests with their labels, checks, builds and last results (gray: in a
fork you don't trust). **Test selected**, **Test everything due**, **Pause automatic testing**
(otherwise it tests what is labelled `needs-test` every 15 minutes), **Stop after this test**,
**Put my add-on back**, and whether to post results on GitHub. Double-click a row to open it.
While a test runs, a line under the buttons shows what it does (getting the build, starting
Archicad, check 2 of 6, step 37 of 160, quitting, putting the add-on back) with the time it has
taken, and **Stop now** ends it at the next safe point: between two steps, or while it waits for
Archicad. The Archicad the test started is asked to quit and closed by force if it has not after a
minute (`stopQuitTimeout`, never an Archicad that ran before the test), the add-on is put back
and nothing is posted. With a Tapir that has `ShowScriptProgress`, the Archicad under test shows the
same progress in its Tapir Palette (when the palette is open): a ring with the share of check files done over the
Run button, `Tapir check 2 of 6: <check>` in place of the script list, and a red Stop button that stops the test
as **Stop now** does.

**Finding a pull request.** The filters above the list combine, and the count next to them says how much of the
list they show (*12 of 72 shown*); **Reset filters** shows everything again.
- **Find** looks for its words in the number and the title. `#12` finds the numbers that start with 12.
- **Label** has the labels that occur in the list.
- **State** goes by the results for the newest commit (one for an older commit does not count):

  | State | What it shows |
  |---|---|
  | Ready to test | marked `needs-test`, its build is there, and nobody has tested it yet |
  | To try by hand | marked `needs-try`, its build is there, and nobody has tried it yet |
  | Failed | the last test in one of the Archicads failed, or a try by hand found a problem |
  | Passed | tested or tried, and nothing failed |
  | Build missing | no build to test: it failed, still runs or was not made (the Builds column says which) |
  | Held, no merge yet | labelled `needs-maintainer` or `do-not-merge`: it is not merged until a person takes the label off, also when its test passes |

  A pull request can be in more than one of them, as *Passed* and *Held*, but one that is held is never under *Ready to
  test* or *To try by hand*. The combined test build is labelled `do-not-merge`, so it is under *Held*.

The filters only change what you see. Automatic testing and **Test everything due** test what they hide too, and **Test
selected** tests only rows that are selected and in the list as you see it. A refresh keeps the filters and the
selection, and the next start has the same filters (`"listFilter"` in the configuration).

The runner only works while the Archicad it tests is closed, and never touches an open one: close
Archicad and the next pass runs.

**Testing while you work.** With `"hidden": true` (`setup` asks on Windows, and suggests it) the runner starts
Archicad on a Windows desktop of its own, which is never shown: the test Archicad takes no focus
and covers nothing, even while you work in another Archicad version. If it stops at a dialog
there (licence, project recovery), its message says so; `show` switches the screen to that
desktop, with a small window to switch back.

**Several at once** (Windows). **Test up to 4 at once** in the window (kept as `"atOnce"` in the configuration, so
automatic tests use it too), or `test --at-once 4`, tests up to four pull requests at the same time, each in an
Archicad of its own with its own build. Only the starts happen one after the other, as each takes about a minute:
the build takes the place of your Tapir, and as soon as that Archicad has it loaded your own file is back, before the
next one starts. So do not start an Archicad yourself while one of the runner's is starting: it would load that test's
build. The line under the buttons says what each one does, and their windows stand side by side in quarters of the main screen.
- Each test knows its Archicad by its process: it never sends anything to, waits for or closes another one.
- `main` and the combined build come first, and the members of a combined build wait until it is done. The versions of
  one pull request are tested one after the other, as its results count them ("1 of 2 versions").
- `main`'s own test, with every check, is shared by all of them (`MainInParts`): each gets checks that take about as
  long (timed in the test before, `check-seconds.json`), and one result is posted. What failed, or did not run, is run
  again in one more fresh Archicad, and that result counts; the result says so and names what passed only then.
- Another Archicad starts only with 5 GB of free memory, unless it is the only one; the others wait.
- The next pull requests' builds are fetched while the tests before them run (`runner_ahead.py`), also with one Archicad.
- A check that stops its Archicad, or **Stop now**, works as with one: the others go on, or all are closed.
- It needs an `"addonFile"` for that Archicad: the full path of your Tapir in Archicad's Add-Ons folder, which your
  user must be allowed to write. `setup` sets it where Archicad needs it (up to 28); for Archicad 29 and later put your
  Tapir there and add the line yourself. An Archicad whose Tapir is in the add-on list only is tested one at a time, as
  every Archicad reads that one list; with none to run at once the checkbox is gray.
- `trial`, `check` and trying by hand stay one at a time.

**Hot swap builds** (Windows, Archicad 30 build 3001 only). Normally every test starts an
Archicad of its own, about a minute each. With this checkbox (`"hotSwap"` in the configuration, or `test --hot-swap`),
the Archicad of a test stays open, and the next test gets its build into it and a new project, in about 15 seconds. It
helps most with many small pull requests, and goes together with *Test up to 4 at once*.
A fresh start stays the measure of what is right:
- What fails in an Archicad that was already open is run again in a fresh one, and that result counts. Archicad keeps
  more than its project: a font name an earlier check had used was "found" by the next one. A check that passes only
  because of an earlier test would not be noticed this way, so the result on GitHub says that it was hot swapped.
- `main` and the combined build always get a fresh Archicad, and so do checks of the palette, script windows,
  notifications and the start, which stay those of the first build.
- A build that changes what a command accepts, or has fewer commands, gets one too, as Archicad keeps that from its
  start; and so does a test whose new project is not the one a fresh start opens (File > New takes the template of
  your own *New Project* settings).
- An Archicad is closed after ten builds or above 6 GB, when a new one needs its memory, and at the end of each pass.

It needs a loader add-on (`hotswap/TapirHotSwap_AC30_Win.apx` in the runner's own folder, `%LOCALAPPDATA%\TapirRunner`),
which is in no download and not in this repository yet. When an Archicad does not start with the loader, the test runs in a fresh one without it, and so
does the rest of the pass. Without it, or without an `"addonFile"`, the checkbox is gray. The loader
relies on places inside Archicad that are different in every version; `VERIFIED` in `runner_hotswap.py` names the builds
it was tried with, and in any other Archicad every test starts its own.

## What a test does

For each pull request and each Archicad version:

1. skips it if you already reported on its current commit, if its current commit already failed the
   Archicad test on some version (a failed `archicad-test/AC<version>` status, from anyone: one failure keeps
   it from merging, so its next commit is tested instead; a combined build leaves such a member out too;
   `test --retest` tests it all the same; an international (INT) Archicad still tests a commit that failed
   only in another language's Archicad, as a trusted tester's INT pass outweighs such failures, on every version,
   and the runner remembers each Archicad's language from its last start; a status from before the language
   was in it is read from the result comment it links), or if its branch is in a fork you don't trust;
2. fetches the pull request's check files and the add-on the repository's **Archicad Add-On Build
   Check** built for that commit. The checks are its own (`archicad-addon/Test/checks/*.json` it adds or
   changes), which prove its change, and the related ones: the existing checks of the commands its
   change reaches, through the helpers it changes or the shared schema definitions, which find what it
   breaks elsewhere. The build check lists them (`tools/related_checks.py`, its artifact *Tapir related
   checks*); the Checks column says *2 + 7 related*. Every check runs instead (the column says *all*) for
   a new Archicad version (a `claude/devkit-` branch), a change the list can only test with every check
   (`devkits.json`, the build files, a resource), a change labelled `needs-test` that no check reaches,
   a build from before the list when the pull request is labelled `needs-test` and has no check of its
   own, and with `--every-check` or **Run every check**. Every check runs on `main` once a day anyway
   (the baseline, below), so a pull request is not run against the whole folder for a change that
   cannot reach most of it;
3. loads that build instead of your Tapir, starts Archicad with the template, runs the checks,
   asks Archicad to quit, and puts your Tapir back;
4. posts one comment whose first line can be read by a workflow:
   `tapir-test: AC28 GER PASS 12/12 build 1a2b3c4 tapir 1.7.1 (2 of 5 versions)` (Archicad version and
   language, and where that version stands among the versions this pull request is tested on: a pass tests
   one version after the other, and auto-merge merges a pull request your runner passed once its last
   version is in; a failed result adds `new <n>` after the Tapir version, its failures that `main` does
   not have in your Archicad). Not every pull request is tested on every version you have: a version none of its checks
   runs on (`minArchicad`) or its build made no add-on for is left out, a pull request that changes no add-on
   code (only checks, docs, examples) is tested on your first version only (unless it fixes an open
   `test-blocker` issue, whose failure may be on one version only), and a `Test on: AC30` line in its
   body (a change only that version runs) keeps it to the versions it names; without that line, a fix of an
   open `test-blocker` issue is tested only on the versions the issue fails on (as its title names them), and
   auto-merge merges it on that pass; a new Archicad version and `--every-check` are tested on all,
   followed by the counts and only the failures, grouped by check, as they are what a fix needs, and
   then every check file it ran with its rows passed, so the result says which checks it tested (the
   window, `test` without `--post` and `trial` show every row). A check file that took 10 seconds or more
   has its time there, and a line under the counts names the ones over a minute, slowest first, with the
   time of all, so a test that takes hours shows which checks make it long.
   From every tester, `.github/workflows/archicad_test_status.yml` turns that line into the commit status
   `archicad-test/AC<version>` on the pull request's head (success or failure); a failure
   holds back the issue bot's auto-merge, and the comment starts no Claude re-review.

**The combined build.** Twice a day `.github/workflows/test_bundle.yml` merges every pull request
labelled `needs-test` into one build and keeps one pull request open for it, *Combined test build*
(branch `test-bundle`, labelled `do-not-merge`; never merged). The runner tests it first, with the
checks of all its members, in one Archicad session per version instead of one per pull request, and
posts the result there and, on each member whose own and related checks all passed, their result
for the member's head (the comment says it came from the combined build), so the member's status and
auto-merge follow as if it was tested alone. It runs one member's checks after the other, those with the
fewest first and a member run with every check last, and posts a member's result as soon as its checks have
run, not when the whole session ends. That result names the member's own place among the versions it is
tested on, as a test of its own would ("1 of 1 versions" for a change only to checks), so auto-merge does
not wait for versions it gets no result from. A member you already have a result for on that version, at
that head, is left out of the session, so a combined build made again an hour later tests only what is new
in it. A member with a failure gets no result from it and is
tested alone right after, so a failure is always found on its own build. The runner only uses a list
of members that the workflow vouched for (the commit status `test-bundle`, naming the list's SHA-256),
and posts only on pull requests labelled `needs-test` at the head the list names. Until the combined build is tested on your machine its members wait
(*waits for the combined build #n*), and a pull request or commit newer than it waits for the next one;
nothing waits for a combined build more than 26 hours old, one whose build failed, or one with no build
two hours after it was made.
Tested alone, as before: what it left out (its body says why: a failed test of that head, no green build
yet, a conflict with the others), what is not from this repository, what you name (`test 3673`), and a
member the combined result does not pass (a failure of its own, a check of its that did not run, or a
failure that belongs to no check, such as Archicad not quitting). Turned off with the repository
variable `TEST_BUNDLE=false`, everything is tested alone again.

**The oldest first.** After the combined build and the pull requests that fix a test blocker, the oldest pull request is
tested first: what passes first is merged first, so the older ones do not get merge conflicts with newer ones. One whose
previous commit failed is still tested ahead of them.

**Main itself (the baseline).** Before the pull requests of each Archicad version, a pass tests the newest
build of `main` with every check, at most once per build of `main` and once every 20 hours per Archicad version, and
posts the result on the issue `test_bundle.yml` keeps open for it (labelled `test-baseline`, opened by
github-actions[bot]; nothing else is used). It sets no status: it says which checks fail on `main` in
your Archicad and language, so the review does not blame a pull request for a failure `main` has too,
and so what is broken in what was already merged shows up on its own. Not when you name pull requests
(`test 3673`) or test every open one.

**Blocker fixes first.** A pull request whose body says it fixes (`Fixes #n`) an open issue labelled
`test-blocker` is tested before the others, right after the combined build: the pull requests that issue
parked wait for it.

**A fix first where it failed.** A pull request whose latest result on an Archicad version failed for an
older head is tested on that version first, before the round of every version: the fix of a failed test is
known to work there, or not, within minutes of the pass starting, instead of hours later when the round
reaches that version, and the next fix round starts sooner. Its results are numbered in the order they are
tested, so "(1 of 3 versions)" is still its first and auto-merge waits for its last.

**How your Tapir is left alone.** Archicad keeps the list of add-ons from *Add-On Manager* in the
registry (`HKCU\Software\GRAPHISOFT\Archicad\Archicad <version> …\Add-On Manager\Include` and
`…\Disable`). For a test the runner copies the build to `%LOCALAPPDATA%\TapirRunner\builds`,
adds it to that list, leaves every other Tapir out (including one in the `Add-Ons` folder), and
afterwards writes both lists back exactly as they were. The previous lists are saved to a file
first, so after a crash or a power cut the next run, or `restore`, puts them back. Configurations
with an `addonFile` (written by hand for the first version of the runner) still swap that file
instead.

**On macOS** the same two lists are in Archicad's preferences, the domain
`com.graphisoft.AC-ARM <version> <language> v1` (`~/Library/Preferences`) under `Add-On Manager`,
with `lan.null2:///` URLs. The runner reads and writes them with `defaults` (a plist edited directly
can be overwritten by the preferences daemon's cached copy), copies the build to
`~/.local/share/TapirRunner/builds`, and leaves the tester's Tapir out of the list. A Tapir in the
Archicad folder's `Add-Ons` is swapped instead, on every version: switched off there, it keeps the
build from loading too, as on Windows up to Archicad 28 (#1150), so `setup` sets `addonFile` for it.
The runner swaps that `.bundle` with `ditto`, which keeps its signature and extended
attributes, and keeps the original in `~/.local/share/TapirRunner/originals` meanwhile: a copy
left in `Add-Ons` would load next to the build. Archicad is started with `open -n -a` and brought
to the front through System Events (macOS asks once to let the terminal control it): started in
the background, it can wait on its splash screen without an API port until it is activated.

**Archicad 25-28 with Tapir in the `Add-Ons` folder** (where the Tapir Installer puts it): these
versions do not load an add-on from the list while the same add-on is switched off at its usual
place; they say some add-ons could not be loaded and load neither (#1150). `setup` then sets
`addonFile` for that Archicad, and the runner swaps that file, which needs administrator rights
(run it as administrator). The add-on list worked this way on Archicad 30 (#1088); Archicad 29 is
not tested yet. A Tapir that is only in the add-on list is no problem on any version.

Ports follow the order in which Archicads start, so the runner asks each connection for its
Archicad version and finds the right port itself. It only ever closes the Archicad a test started,
never one you run yourself, and waits only for that one to quit. As soon as Tapir answers in that
Archicad, and again before every check, the runner turns on Tapir's dialog auto close
(`SetDialogAutoClose`), so a message Archicad shows by itself (Archicad 26-30 GER said a few seconds
after opening a template that elements lie on stories that are not visible) is answered with its
default button instead of holding up every later command; `check` in your own Archicad and a try by
hand leave it as it is. When Archicad stops answering all the same, the report keeps the rows so far
and names the check and step it stopped at. When it shows a dialog at the end
of a test, or has not quit after `quitTimeout`, the runner writes what the dialog says into the
result (a failed `quit` row) and closes that Archicad by force; its untitled project is never
saved. Only if that fails too does the test build stay loaded: close Archicad and use **Put my
add-on back** (or `restore`). A dialog during the start (project recovery,
licence, a template Archicad cannot read, add-ons that could not be loaded) stops it within seconds
instead of waiting out `startTimeout` (Windows; on macOS the runner does not see dialogs yet and
waits). The runner writes what the dialog says and which template it opened into the log, closes
that Archicad by force (its untitled project is never saved) and puts your add-on back, as it does
after `startTimeout`: a dialog on the runner's hidden desktop could not be answered anyway. To see
it, start that Archicad yourself by double-clicking the template the log names; a wrong template is
changed with `blankTemplate` in the configuration. Setup picks the stock template in the Archicad's
defaults folder in any language (a name with the word template, "Vorlage", "Modèle", ...; then Graphisoft's
numbering), not a special one (MEP, landscape) whose defaults may lack what the checks place, as a German
Archicad 30 got (#3709, #3718); a template the older rule had picked is replaced by that rule when the runner
starts, and so is one whose file is gone; one you chose, from that folder or anywhere else, stays. When the template in
`runner.json` is not the one setup (*Settings*) finds, setup shows both and asks which to keep, the found one
first (#3786); `setup --yes` keeps yours. Every posted result names the template in its last line. An Archicad that answers on its port but not with Tapir
(the test build did not load) stops the start after a minute, on both systems: the log then says
what Archicad answered and that its Add-On Manager shows whether TapirAddOn is listed and loaded,
not that a dialog waits.

**After a crash.** When Archicad crashes in a check, or stops answering, that check gets the failed rows
(*connection*, *crash*), and the runner starts Archicad again for the checks after it, at most three times a
test; the rest is then *not run*. One check that crashes Archicad no longer leaves every check after it
untested: in a combined build, only the member whose check it is loses its result.

**Unsaved work from a crash.** After a crash, or when it is closed by force, Archicad keeps the open
project in its AutoSave folder (`AutoSave-<version>`, or `AutoSave-Archicad-<version>` as Archicad 30
names it, `-1`, `-2` … per open Archicad, in your
`Graphisoft` folder: `C:\Users\<you>\Graphisoft` by default) and empties it on a normal quit, also after
"Don't Save". Started with a template, as the runner starts it, that Archicad first asks whether to open
the recovered project, and declining deletes it for good. So the runner does not start an Archicad
whose AutoSave folder holds files: a pass skips it with a note, and the window shows that note once
as a warning. Start that Archicad yourself, open the recovered project and save it (or close it
without saving if you don't need it); the next pass tests it again. The languages of a version share
these folders. On Windows a folder that an open Archicad uses does not count, so an open Archicad 30
GER does not keep Archicad 30 INT from being tested. An AutoSave folder moved in
*Options > Work Environment > Data Safety* is named with `"autoSaveFolder"` in that Archicad's
configuration (the folder that holds the `AutoSave-<version>` or `AutoSave-Archicad-<version>` folders,
or a list of them). What the
Archicad a test started leaves there, when the runner closes it by force or it crashes, is the test's
own empty project: after the test the runner moves it to `autosave-of-tests` in its state folder
(the last five are kept), but only when that test found no unsaved work, its Archicad is closed, and
the folder was begun within two minutes of the test starting it, so work from the same version in
another language stays where it is.

**When the window seems stuck.** The window writes every line of its log, with the date, to
`runner-log.txt` in `%LOCALAPPDATA%\TapirRunner` (`~/.local/share/TapirRunner` on macOS), and the
questions it asked with their answers. When the window has not redrawn for a minute, or a test has
reported nothing for 20 minutes, it writes where each of its threads is to a `hang-<date>-<time>.txt`
next to it, once per such stretch, and says so in the log. Attach both files to a report about a runner
that stopped moving.

## Command line

| | |
|---|---|
| `prs` | one line per open pull request: own branch or fork, commit, labels, checks, built versions, last results |
| `test` | what is labelled `needs-test`; `test 869 870` those; `test --all` every open non-draft one |
| | `--ac 30` (repeatable; `--ac "30 INT"` one language of a version), `--every-check`, `--no-post`, `--retest`, `--brief`, `--at-once 4`, `--hot-swap` |
| `check [files]` | run checks against an Archicad that is open with an empty, untitled project (default: this checkout's `archicad-addon/Test/checks`); finds the port itself |
| `try 3373` | try a change by hand (below): its build in an Archicad you see, your Tapir back when you quit it, then what you found is posted; `--ac 29`, `--no-post` |
| `trial --ac 30 --build x.apx [files]` | the whole load, start, check, quit, restore cycle with a build of your own (an `.apx`, or a `.bundle` on macOS), no GitHub |
| `record --out x.json` | write a check from the commands you send through it (below) |
| `restore` | put your add-on back after a test that did not finish |
| `show` | (Windows) switch to the runner's own desktop, to answer a dialog of a hidden Archicad |
| `bench` | speed and token benchmark of the open Archicad (below); `bench-compare old.json new.json` compares two runs |
| `once`, `poll` | one pass, or a pass every `pollMinutes`, over what is labelled (for a scheduled task) |

`--config` is only needed for a configuration somewhere else than the default. `--brief` prints
the verdict line and at most five failures instead of the whole table. Exit codes: 0 passed or
skipped, 1 a check failed, 2 the runner stopped.

## Trying a change by hand

Some changes no JSON check can test: a dialog, the palette, a menu, a message Archicad shows (the
*Share a Script* dialog of #3373). A person has to try those. The pull request says how, under a
heading with "Try" in it (or "How to test", "Test in Archicad", "Test by hand"), for example:

```markdown
## Try it in Archicad

1. Open *Tapir > Share a Script...* and pick any script.
2. The dialog shows the whole file, one field *Credit me as (optional)* and *Share*.
3. Click *Share*: with no service set up yet it opens the website.
```

and is labelled `needs-try` (`tryLabel` in the configuration). The window lists such a pull request
even without checks, with *try* in its Checks column. Select it and click **Try selected by hand**
(or run `try <number>`): a window shows those steps and the Archicad versions it was built for (the
newest of yours by default), and **Start Archicad with this build** loads the build as a test does,
but starts Archicad where you see it, also when tests run hidden, with an empty project. Try the
change, then quit Archicad without saving: your own Tapir is put back at once, as after a test.
Then click **It works** or **Something is wrong**, with what you did and saw, or close the window to
post nothing. Automatic testing waits while that window is open; **Stop now** closes Archicad as it
does a test's.

A try, like a test, counts only for the commit it names (`build 1a2b3c4`): auto-merge needs a trusted
tester's *WORKS* for the pull request's head. So when a pull request gets a new commit after it was
tried (a fix of the bot, or `main` merged in), its row starts its Last column with *try again: new
commit since the last try*, in orange, the status line names it, and each result for an earlier commit
says *(older commit)*; `prs` adds the same `| try again ...` to its line. A pull request labelled
`needs-test` gets *test again* the same way, though an automatic pass tests a new head by itself.
`.github/workflows/try_again_notice.yml` also mentions the people who tried it on the pull request
once the new commit is built.

What is posted starts with a line of its own, `tapir-try: AC29 INT WORKS build 0d36b57 tapir 1.7.1`
(or `PROBLEM`), then your words quoted. Unlike `tapir-test:` it sets no commit status, as a person's
impression is no pass or fail of the change; a `PROBLEM` starts the review bot, which looks for the
cause in the change. The runner never tries anything by itself: every try starts with your click,
and a branch in a fork you don't trust is not tried either.

## Benchmark

`bench` (or **Benchmark open Archicad** in the window) measures how fast Tapir answers and how
many tokens its answers cost an agent, the same way every time, so runs on different builds,
Archicad versions or machines can be compared. Open Archicad with a new, empty project and do not
save it; it takes a few minutes (2.5 on Archicad 30 with an ordinary PC).

It seeds the project with columns, walls and slabs (60/30/10 %) up to each scale of the suite
(100, 1000 and 5000 elements), and at each scale times every case: whole-project reads, details
with and without a field filter, property values, bounding boxes, quantities and a move of every
element. Fixed reads (properties, layers, libraries, favorites) and pings run once; bursts of 1 to
16 parallel calls show throughput and whether anything fails under load. Then it deletes what it
made, also when stopped. For each case it records p50/p95 milliseconds, milliseconds and tokens
per element, the answer's size, its tokens as the indented JSON the Tapir MCP server returns, and
the tokens of the first page of 100 items that server hands out for a long list.

| | |
|---|---|
| `bench --quick` | 100 elements, 2 runs per case: about a minute, for a first look |
| `bench --scales 100,1000` | other scales than the suite's |
| `bench --read-only` | the reads on the open project as it is (up to each scale); creates and moves nothing |
| `bench --exact-tokens` | counts tokens with Anthropic's `count_tokens` (`pip install anthropic`, an API key) instead of estimating; it sends the measured answers to the API, so use it with `--read-only` only on projects you may share |
| `bench --brief` | only the headline, errors and what changed against the last run |
| `bench-compare old.json new.json` | every case whose p50 or tokens moved more than `--threshold` % (default 15; time changes under 5 ms never count); exit 1 when one got worse |

Results go to `benchmarks/` next to the runner's configuration as `<time>_AC<version>_tapir<version>.json`
with a Markdown report beside it, and each run is compared with the last run of the same Archicad,
suite version and scales. The cases are data in [benchmarks/standard.json](benchmarks/standard.json):
add cases freely, but raise its `version` when you change an existing one, since results are
matched by case id and scale. Estimated tokens count a GUID as 24 tokens and the rest as one per
3.4 characters; compare estimates with estimates.

## Writing checks

### By recording

With Archicad open on an empty, untitled project:

```
python tapir_test_runner.py record --out ../../archicad-addon/Test/checks/my_command.json --title "MyCommand keeps the height"
```

Send your commands to port **19800** instead of 19723 (a Python script, Grasshopper, the Tapir
MCP server); the runner passes each one on to Archicad and its answer back. Press Ctrl+C when
done. The file has one step per command; element guids an answer returns are saved as `${g1}`,
`${g2}`, … and used in the later steps; the answer's other values (up to twelve per step) are
expectations. Delete the ones that don't prove anything, then run it:

```
python tapir_test_runner.py check ../../archicad-addon/Test/checks/my_command.json
```

### In every language's Archicad

A check runs in testers' Archicads of every version and language, each with its own template and library:
German Archicad's template has other attributes, layouts, Project Map and tool defaults, and its library
other names. So a check relies on nothing the template gives (#4003):

- it makes the attributes, elements, layouts and library parts it uses, and sets the settings it relies on
  (a window's marker, a door's size), instead of taking the template's;
- it finds them by what it saved (`"save"`), by GUID or by type, never by place in a read-everything answer
  (`attributes[1]` of `GetAttributesByType`, the first Object of `GetAvailableLibraryParts`), by how many the
  template has (`"len"` of `GetDatabases`), or by a name another language translates ("General GDL Object");
- it never expects an English text that Archicad writes, only Tapir's own.

The add-on build check's `guardrails` job fails a new or changed step that does what a script can see of
this; `python tools/check_guardrails.py --template-audit` lists it for every check. A result names the
failures that are new with a change apart from those `main` has too in the same Archicad, so a failure that
only German Archicad has on `main` is the check's to fix there, never by weakening or gating it.

### By hand

A pull request adds a JSON file to `archicad-addon/Test/checks/`. Example:

```json
{
  "title": "DeleteElements with a nonexistent guid (#749)",
  "minTapir": "1.6.0",
  "steps": [
    {"id": "real wall", "command": "CreateWalls",
     "params": {"wallsData": [{"begCoordinate": {"x": 700, "y": 700}, "endCoordinate": {"x": 703, "y": 700},
                               "zCoordinate": 0, "height": 2.5, "thickness": 0.2}]},
     "save": {"w1": "elements[0].elementId.guid"}},
    {"id": "[real, bogus]", "command": "DeleteElements", "creates": false,
     "params": {"elements": [{"elementId": {"guid": "${w1}"}},
                             {"elementId": {"guid": "00000000-0000-0000-0000-00000000BEEF"}}]},
     "expect": [{"path": "executionResults[0].success", "eq": true},
                {"path": "executionResults[1].success", "eq": false}]}
  ]
}
```

- `command`: a Tapir command, or an official one with the `API.` prefix.
- `params` may use `${name}` for values saved by earlier steps.
- `save`: name → path into the answer (`a.b[0].c`, `elements[*].elementId.guid`). A key with dots in it is
  found too: `elementFields[0].fields.defSegment.zOffset` reads the value `GetElementFields` returns
  under the key `defSegment.zOffset`.
- `expect`: `path` (or `expr`, arithmetic over saved values) with one of `eq`, `ne`,
  `approx` (+ `tol`), `lt`, `gt`, `len`, `contains` (a text in a string, or a value among the
  items a `[*]` path gives), `exists`; `name` labels the row. The
  expected value may use `${name}` too (`"eq": "${surface}"`). `len` may be an expression, where
  `count(${name})` is the number of items of a list saved with a `[*]` path: `"len": "count(${before}) + 1"`
  asserts exactly one item more than before.
- `expectAny`: a list of `{"name": ..., "cases": [[rules], [rules]]}`, each one row that passes when every
  rule of any one case passes, for a value that may be found in more than one place of an answer
  (`walls_slabs_zones_modify.json`: each corner of a zone at any of the outline's first four points, as the
  outline may start at any corner). A case that holds whatever Archicad did proves nothing.
  A rule in a case may be an `expr` over a value an earlier step saved. Older runners skip the key.
- `allowEnvelopeError: true` keeps a step going when Archicad refuses the command itself (its answer is
  then `{"__envelopeError__": {"code": ..., "message": ...}}`, e.g. code 4001 with no project open);
  otherwise such an answer fails the step and ends the check.
- Every element a step creates is deleted at the end; set `"creates": false` on steps that
  don't create anything. `teardown` steps run last. After each check the runner also deletes the
  elements of the `requiresEmpty` types that were not in the project when the run started, so an
  element one check could not delete does not stop the later ones at `scratch project`; the result
  names the check that left it ("it left 1 Wall element(s) behind") in its list of check files.
  A check that closes the project (`CloseProject` closes Archicad's only project on Windows) is
  followed by `NewProject`, so the later checks still run; its list entry says so ("it closed the
  runner's project"). That project takes the template of Archicad's New Project settings. Archicad
  refuses every command while no project is open, `NewProject` too, so when none opens the runner
  starts Archicad again for the checks after it, as after a crash.
- In an Archicad the runner started, the template's own elements of a check's `requiresEmpty` types are
  deleted before that check (the German example templates hold Labels, Lines, Texts and Pictures); its
  list entry says so ("the template's project held 5 Label element(s)"). `check`, in your own Archicad,
  deletes nothing of your project: such a check stops at `scratch project` there.
- Checks run on every language version of Archicad, each with its own template and defaults (stair
  rules, pens, layers, units). Send every value the result depends on, and prefer differences
  (one more riser adds the going) over absolute values (the run is 4.15 m), which a template can shift.
- `minTapir` skips the file on older add-ons, `minArchicad` (e.g. `"27"`) on older Archicad
  versions, for commands that need a newer Archicad API. `requiresEmpty` changes the element
  types that must be absent.
- A check that places MEP elements or adds MEP preference tables (`CreateMEPElements`,
  `CreateMEPRoutingElements`, `CreateMEPFlexibleSegments`, `ModifyMEPPreferenceTables`,
  `CreateElectricalPanels`, `CreateElectricalDevices`) is skipped in an Archicad whose license has no
  MEP domain (`availableDomains` of `GetProductVersionInfo`, Archicad 29 or later), as Archicad refuses
  them there. `"requiresDomain": "MEP"` asks for it without those commands, `"requiresDomain": []` runs
  the check anyway, for one that expects the refusal.
- `"skipInLanguage": {"GER": "why"}` skips the check in an Archicad of that language (`languageCode` of
  `API.GetProductInfo`), whose template lacks what the check needs and no Tapir command can add: the
  default Railing of the GER template has no rails, inner posts or baluster sets (#3918). The row says
  "skipped in Archicad 30 GER: why". Never for a value a template shifts (send it, or compare
  differences), nor for an element a check can make itself.
- `"skip": {"issue": 3650, "why": "..."}` takes a check out until that issue is fixed, when it makes
  Archicad quit and the checks after it never run. Every run lists it first ("skipped (until issue
  3650 is fixed: ...)"), the build check (`tools/check_contracts.py`) prints it, and its issue carries
  the `skipped-check` label. Only a maintainer adds it. The pull request with the fix removes it, so
  its own test runs the check again.

`checks/` holds examples taken from the October 2026 verification of #747-#753.

## For Claude Code

`setup --install-claude-skill` (or the question in `setup`) copies
[claude-skill/tapir-pr-test/SKILL.md](claude-skill/tapir-pr-test/SKILL.md) to
`~/.claude/skills/`. With it, "test the open pull requests on AC30" makes Claude run
`prs` once and `test … --brief --no-post`, and read one line per pull request and version
(plus at most five failure lines) instead of reports, source or Archicad itself. The token
stays with the runner; Claude never sees it, and it posts only when you ask, and then lets the
runner post its short result (the verdict, the counts, the failures and the checks it ran) rather
than posting a report itself: a report is a table of every expectation, often tens of thousands of
characters. The runner keeps that copy current: when it checks for a newer runner (at start and
every three hours, unless `"autoUpdate": false`), it also puts `main`'s skill over the copy in
`~/.claude/skills/` and the one in its own folder, if they are there.

## Safety

The runner installs native code from a pull request. Hence:

- only pull requests whose branch is in this repository are tested, plus forks you list in
  `trustedForks` (`setup` suggests only your own), and a pull request from its author's own fork
  when the author is an owner, member or collaborator of the repository (who could push the same
  branch to it; the same people whose results count); `allowForks: true` trusts every fork;
- only builds made by this repository's own build check are installed;
- checks are data. The runner itself is the only code that runs; a check can send Tapir
  commands to an untitled, empty project and nothing else. Expressions allow `+ - * /` only;
- the token is kept in Windows Credential Manager for your Windows user (on macOS in your login
  keychain); `TAPIR_RUNNER_TOKEN` still overrides it;
- use a separate user account for the runner if you can.
- it names its version (the date and commit of its last change, e.g. `2026-12-02 (98019b9)`) in
  the window's title, with `--version` and under every result it posts. The website's zip carries it
  in `VERSION`; a git checkout reads it from git.
- a result is posted only when something was tested. When every check of a pull request needs a
  newer Archicad (`minArchicad`), Archicad is not started at all, and a run that scored nothing
  posts nothing (it posted `FAIL 0/0` before). It remembers such a commit in `untested.json` in its
  state folder, so the next pass does not start Archicad for it again (`test --retest` does). A posted FAIL starts the review bot, which reads
  the failing rows and says what causes them (`claude_pr_review.yml`).
- what it posts holds nothing of your user profile. Every comment goes through one function, which
  writes your home folder (`C:\Users\<name>`, `/Users/<name>`, also as `/` and as JSON's doubled `\\`)
  as `~`, and your user name where it is a folder of another path as `<user>`, before it is posted. The
  first line, which the workflows read, is never changed (#3812).
- `"neverPost": ["word", "regular expression", ...]` in the configuration keeps a result off GitHub
  when its text holds one of them (case is ignored; an entry that is no valid expression is matched as
  plain text), e.g. your name, your machine's or your office's. Such a result is not posted: the report
  and the window keep it and say which entry matched, which is never part of a comment. The runner
  remembers that commit like one with nothing to test, so the next poll does not test it again (`test
  --retest` does). In a combined build, a member whose result holds an entry gets none from it, and is
  tested alone. A `tapir-try:` note that holds one is not posted either: change the note and post again.
  The list stays in your `runner.json` and is sent nowhere.
- it updates itself. At start and every three hours (the window and `poll`; `prs`, `test` and `once`
  only say so at start) it compares its own Python files with `main`'s, through GitHub's listing of
  this folder. When they differ it downloads `main`'s changed files between two tests, never during
  one, checks each against the id GitHub lists and that a Python file compiles before it writes any,
  and starts again with the same arguments. Testers left the window open for days and never saw the
  old *Update the runner* button, so results came from runners without the fixes since (#3774).
  `"autoUpdate": false` in the configuration keeps the button instead. A result posted by a runner that
  knows it is behind says so under it. The same check puts `main`'s Claude Code skill over the copies
  that are there (`claude-skill/` here and the one `setup` put in `~/.claude/skills/`), which the
  update of this folder's own files never reached. A git checkout is not checked: git shows what changed. The
  first download is the website's guide, step 2, which links to `TapirTestRunner.zip` (`site_data.yml`
  packs it from `main` with `tools/package_test_runner.py`); a runner from before this cannot update
  itself and is downloaded once more.

## Verified so far (Windows)

- 2026-10-16: `check` on AC26 and AC28 (Tapir 1.7.0/1.7.1): all six example files run, clean up
  after themselves and report exactly the issues still open in the release. `trial` on AC26, the
  full cycle with the release build: install, start with a stock `.tpl` (opens as an untitled
  project), 57 checks, `QuitArchicad` (quits in seconds even with a changed untitled project, no
  save dialog), restore. About two minutes. The GitHub side of `once`: finding pull requests,
  reading their check files, downloading the build check's artifact for the head commit.
- 2026-10-18, AC30: `setup --yes` found AC28-AC30, their stock templates and the Tapir each loads
  (from Program Files, the `Add-Ons` folder or a dev folder). `trial` with the 1.7.0 release
  build through the add-on list: 61 checks in 1 min 42 s, the two issues still open in 1.7.0
  (#425, #749) reported, the add-on list identical before and after. A start that waits at a
  dialog (project recovery) and an interrupted run were put back by `restore`. `record` through
  port 19800 and replaying the file with `check`. The window opens and lists errors in its log.
  Archicad 30 on that machine crashed on every quit, with or without checks; the report shows it
  as a warning line and the add-on is still put back.

## Verified so far (macOS)

- 2026-11-04, Archicad 29 INT on Apple silicon, without starting Archicad: `setup --yes` found
  Archicad 29, its stock template and the Tapir in its `Add-Ons` folder, and wrote the
  configuration. `prs` lists the build check's Mac builds, and the runner downloads one (#1757) and
  unpacks the `.bundle` from the zip in the artifact. The token is saved in, read from and deleted
  from the login keychain. Archicad 29 keeps the add-on list in its preferences as described above.
- 2026-11-04, Archicad 29 INT, with Archicad: through the add-on list, with the `Add-Ons` Tapir
  switched off, Archicad 29 mapped that switched-off Tapir, registered no Tapir command and did not
  load the listed build; the run stopped after `startTimeout`, and `restore` put the lists back
  exactly. Hence the swap on macOS. With `addonFile`: `trial` with #1757's build gave
  `AC29 INT FAIL 112/114 build local tapir 1.8.1`, and `test 1757 --ac 29 --every-check --brief
  --no-post` gave `#1757 AC29 INT FAIL 112/114 build 50069df tapir 1.8.1` (the 2 failures are
  `create_windows_doors_keep_marker.json`, which fails the same way with the release build: the
  template's window and door get no marker there). A trial killed once Archicad answered, then that
  Archicad quit and `restore` run, put the `.bundle` back identical (same files and extended
  attributes). Every start got past the splash screen through the activation, and the Add-On
  Manager lists were identical after each run.

## Not verified yet

- Unsaved work from a crash: the AutoSave folder's name and place come from Graphisoft's support
  articles and one Windows machine (Archicad 26 wrote `AutoSave-26`, Archicad 30 `AutoSave-Archicad-30`
  and `AutoSave-Archicad-30-1`, #3850); on macOS the runner looks in `~/Graphisoft` too, which is not
  confirmed. A tester saw the recovery dialog on Windows.
- `once`/`poll`/`test` posting end to end: no pull request carries the `needs-test` label yet,
  and bot pull requests get no build today; the build check has to be dispatched for them.
- macOS: only Archicad 29 was tried; the add-on list with a tester's Tapir that is only in the list
  (a dev build), posting, and start-up dialogs (the runner does not see them on macOS). The window (`gui`, which needs Python with tkinter, as python.org's Python has) is not tried on macOS
  yet; on macOS it starts from `Start Tapir Test Runner.command`, its Settings button runs `setup` in
  Terminal, and `setup` offers a launch agent (`~/Library/LaunchAgents/com.enzyme-apd.tapir-test-runner.plist`)
  that opens it at login.
