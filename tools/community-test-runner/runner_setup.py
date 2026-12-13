"""'setup': the one-time setup of the community test runner, as a few questions.

Finds the installed Archicads and their stock templates, stores the GitHub token in Windows
Credential Manager (the login keychain on macOS), writes the configuration, and optionally starts
the runner's window at logon (Windows) and installs the Claude Code skill. Nothing in Program Files
or Applications is changed: tests load the pull request's build through Archicad's add-on list (see
runner_windows.AddOnList and runner_macos.AddOnList).
"""
from __future__ import annotations

import getpass
import json
import os
import plistlib
import shutil
import subprocess
import sys
import webbrowser
from pathlib import Path

import tapir_test_runner as r
from tapir_test_runner import host

TOKEN_URL = "https://github.com/settings/tokens/new?scopes=public_repo&description=Tapir%20community%20test%20runner"
SKILL = Path(__file__).resolve().parent / "claude-skill" / "tapir-pr-test" / "SKILL.md"


def ask(question: str, default: str, yes: bool) -> str:
    if yes:
        return default
    answer = input(f"{question} [{default}]: ").strip()
    return answer or default


def ask_yes(question: str, default: bool, yes: bool) -> bool:
    return ask(question + (" (Y/n)" if default else " (y/N)"), "y" if default else "n", yes).lower().startswith("y")


def describe(ac: dict) -> str:
    try:
        tapirs = host.addon_list(ac).tapirs()
        loaded = ", ".join(str(p) for p in tapirs) or "no Tapir loaded yet (that is fine)"
    except RuntimeError as exc:
        loaded = str(exc)
    template = ac["blankTemplate"] or "NO TEMPLATE FOUND"
    return f"  Archicad {r.ac_id(ac)}: {ac['archicadExe']}\n    template: {template}\n    your Tapir: {loaded}"


def pick_template(ac: dict, stored: str, yes: bool) -> str:
    """The template to save for this Archicad: the one setup found (and printed above), unless runner.json holds
    another one the tester keeps. Setup's own earlier pick and a file that is gone follow the found one without a
    question; any other differing template is asked about, the found one first, so the window never shows one
    template while runner.json keeps another (#3786). Run with --yes, a person's own choice stays."""
    found = ac["blankTemplate"]
    if not stored or Path(stored) == Path(found):
        return found
    version = ac["version"]
    if r.template_follows(dict(ac, blankTemplate=stored)):
        why = "no longer exists" if r.template_gone({"blankTemplate": stored}) else "was the runner's own earlier pick"
        print(f"  Archicad {version}: the template changes to {Path(found).name}, its stock template; "
              f"the saved one, {stored}, {why}.")
        return found
    print(f"  Archicad {version}: runner.json has the template\n      {stored}\n"
          f"    and the template found now is\n      {found}")
    if not yes and ask_yes(f"  Use the template found now for Archicad {version}?", True, yes):
        return found
    print(f"  Archicad {version}: keeps {Path(stored).name}.")
    return stored


def token_step(cfg: dict, yes: bool) -> str:
    token = r.get_token(cfg)
    if token:
        try:
            login = r.GitHub(cfg["repo"], token).login()
            print(f"GitHub: signed in as {login} (stored token)")
            if not ask_yes("Keep this token?", True, yes):
                token = ""
            else:
                return login
        except Exception as exc:  # noqa: BLE001 - any failure means the token must be replaced
            print(f"GitHub: the stored token does not work ({exc})")
            token = ""
    if yes:
        print(f"GitHub: no token; set {cfg['tokenEnv']} or run setup without --yes")
        return ""
    print("\nThe runner needs a GitHub token to download builds and post results in your name.")
    print("Create a classic token with only the 'public_repo' scope:\n  " + TOKEN_URL)
    if ask_yes("Open that page in your browser?", True, yes):
        webbrowser.open(TOKEN_URL)
    while True:
        token = getpass.getpass("Paste the token (it is not shown; Enter to skip): ").strip()
        if not token:
            return ""
        try:
            login = r.GitHub(cfg["repo"], token).login()
        except Exception as exc:  # noqa: BLE001
            print(f"  that token does not work ({exc}); try again")
            continue
        host.save_token(token)
        print(f"  signed in as {login}; the token is kept in {host.TOKEN_STORE} ('{host.CREDENTIAL_TARGET}')")
        return login


def logon_task(script: Path, config: Path) -> None:
    pythonw = Path(sys.executable).with_name("pythonw.exe")
    command = f'"{pythonw if pythonw.exists() else sys.executable}" "{script}" gui --config "{config}"'
    subprocess.run(["schtasks", "/create", "/f", "/tn", "TapirTestRunner", "/sc", "onlogon", "/tr", command], check=True)


LAUNCH_AGENT = Path.home() / "Library" / "LaunchAgents" / "com.enzyme-apd.tapir-test-runner.plist"


def launch_agent_plist(python: str, script: Path, config: Path) -> dict:
    """The launch agent that opens the runner's window when the tester logs in to macOS."""
    return {"Label": LAUNCH_AGENT.stem, "ProgramArguments": [python, str(script), "gui", "--config", str(config)],
            "RunAtLoad": True, "WorkingDirectory": str(script.parent)}


def login_agent(script: Path, config: Path) -> None:
    LAUNCH_AGENT.parent.mkdir(parents=True, exist_ok=True)
    with LAUNCH_AGENT.open("wb") as file:
        plistlib.dump(launch_agent_plist(sys.executable, script, config), file)


def install_skill() -> Path:
    target = Path.home() / ".claude" / "skills" / "tapir-pr-test"
    target.mkdir(parents=True, exist_ok=True)
    shutil.copy2(SKILL, target / "SKILL.md")
    return target


def run(config_path: Path | str, yes: bool, claude_skill: bool) -> int:
    if os.name != "nt" and not r.MACOS:
        sys.exit("setup works on Windows and macOS only")
    config_path = Path(config_path)
    cfg = dict(r.DEFAULTS)
    if config_path.exists():
        cfg.update(json.loads(config_path.read_text(encoding="utf-8")))
        print(f"Updating {config_path}")

    found = host.find_archicads()
    if not found:
        sys.exit(f"no Archicad found in {host.ARCHICAD_SEARCH}")
    print("Archicads on this computer:")
    for ac in found:
        print(describe(ac))
    usable = [a for a in found if a["blankTemplate"]]
    # "30" chooses every Archicad 30, "30 INT" (or "30INT") one of two languages of it (#4003)
    chosen = ask("Which versions should the runner test? (comma-separated)",
                 ",".join(r.ac_id(a) for a in usable), yes).replace(" ", "").upper().split(",")
    previous = {r.ac_id(a): a for a in cfg.get("archicads", [])}
    by_exe = {str(a.get("archicadExe", "")).lower(): a for a in cfg.get("archicads", [])}
    archicads = []
    for ac in usable:
        if ac["version"] in chosen or r.ac_id(ac).replace(" ", "") in chosen:
            entry = dict(ac, startTimeout=300, quitTimeout=180)
            # by its id, else by its program: an entry from before a second language was installed keeps its settings
            before = previous.get(r.ac_id(ac)) or by_exe.get(ac["archicadExe"].lower(), {})
            entry.update({k: v for k, v in before.items()
                          if k != "archicadExe" and not (k == "language" and "language" in ac)})
            entry["blankTemplate"] = pick_template(ac, entry.get("blankTemplate") or "", yes)
            try:
                swap = [] if entry.get("addonFile") else host.addon_list(ac).swap_files()
            except RuntimeError:
                swap = []
            if len(swap) == 1:
                entry["addonFile"] = str(swap[0])
                print(f"  Archicad {ac['version']}: your Tapir is in its Add-Ons folder, which Archicad up to 28 does not "
                      "allow next to a test build in the add-on list (#1150). The runner swaps that file instead"
                      + (" and needs administrator rights for it." if os.name == "nt" else "."))
            elif swap:
                print(f"  Archicad {ac['version']}: there are {len(swap)} Tapirs in its Add-Ons folder "
                      f"({', '.join(str(p) for p in swap)}); keep one and run setup again, or the others load next "
                      "to every test build.")
            archicads.append(entry)
    for entry in archicads:  # two of one version, one of them without a language: its results would count for both
        if not entry.get("language") and sum(a["version"] == entry["version"] for a in archicads) > 1:
            print(f"  Archicad {entry['version']} ({entry['archicadExe']}): its language is not in its name; add "
                  f"\"language\" (e.g. \"GER\") to its entry in {config_path}, so its results are kept apart (#4003).")
    if os.name == "nt":  # a desktop of its own is Windows' only; on macOS Archicad starts as usual
        hidden = ask_yes("Start Archicad on a desktop of its own while testing, so it never takes the focus "
                         "or covers your work?", all(a.get("hidden", True) for a in archicads), yes)
        for entry in archicads:
            entry["hidden"] = hidden
    cfg["archicads"] = archicads

    login = token_step(cfg, yes)
    if login and not yes:
        forks = ask("Also test pull requests from these forks (GitHub names, comma-separated; your own is suggested)",
                    ",".join(cfg.get("trustedForks") or [login]), yes)
        cfg["trustedForks"] = [f for f in forks.replace(" ", "").split(",") if f]

    config_path.parent.mkdir(parents=True, exist_ok=True)
    config_path.write_text(json.dumps({k: v for k, v in cfg.items() if not k.startswith("_")}, indent=2), encoding="utf-8")
    print(f"\nSaved {config_path}")

    script = Path(r.__file__).resolve()
    if os.name == "nt" and ask_yes("Open the runner's window every time you log on to Windows?", False, yes):
        logon_task(script, config_path)
        print("  added the 'TapirTestRunner' task (remove it with: schtasks /delete /tn TapirTestRunner)")
    if r.MACOS and ask_yes("Open the runner's window every time you log in to macOS?", LAUNCH_AGENT.exists(), yes):
        login_agent(script, config_path)
        print(f"  added {LAUNCH_AGENT} (remove that file to stop it)")
    if claude_skill or ask_yes("Install the Claude Code skill, so Claude can test pull requests with it?", False, yes):
        print(f"  installed {install_skill()}")

    python = "python3" if r.MACOS else "python"
    print("\nDone. Next:")
    print(f"  window:            {python} \"{script}\" gui")
    print(f"  test what is due:  {python} \"{script}\" test --brief")
    print("Archicad must be closed while the runner tests; your own Tapir is put back after every test.")
    return 0
