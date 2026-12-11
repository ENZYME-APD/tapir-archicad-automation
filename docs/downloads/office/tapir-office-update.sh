#!/bin/bash
# Tapir office update for macOS (https://archicad-api.com/downloads/#office)
#
# Installs the newest Tapir for every user of this Mac, but only when there is a new
# release: run it as often as you like (Jamf, a LaunchDaemon, cron, by hand), it
# downloads nothing while the Tapir it installed is the newest. Run it as root:
#
#     sudo bash tapir-office-update.sh --versions 28,29
#
#   --versions 28,29   the Archicad versions to install for (default: every Archicad found)
#   --force            install the newest release again, even if it is installed
#
# How it keeps downloads down:
#   - It asks GitHub which release is the newest (the address releases/latest
#     points to, which is no download) and remembers the one it installed in
#     /Library/Application Support/Tapir/office-update.txt.
#   - While Archicad is open it waits for the next run, downloading nothing.
#   - A release it could not install is tried again on the next day at the
#     earliest, not on every run.
#   - It downloads the release's TapirInstaller_Mac_office.zip, the same installer
#     that only these scripts download, so the Downloads page can count the
#     installs they make (releases before it have none: then TapirInstaller_Mac.zip).
# Exit code 0 when Tapir is up to date or was installed, another one when not.

set -u
REPO="ENZYME-APD/tapir-archicad-automation"
STATE_DIR="${TAPIR_STATE_DIR:-/Library/Application Support/Tapir}"
STATE_FILE="$STATE_DIR/office-update.txt"
VERSIONS=""
FORCE=0

while [ $# -gt 0 ]; do
    case "$1" in
        --versions) VERSIONS="${2:-}"; shift 2 ;;
        --versions=*) VERSIONS="${1#--versions=}"; shift ;;
        --force) FORCE=1; shift ;;
        -h|--help) sed -n '2,20p' "$0"; exit 0 ;;
        *) echo "Unknown option: $1 (see --help)" >&2; exit 2 ;;
    esac
done
if [ -n "$VERSIONS" ] && ! echo "$VERSIONS" | grep -Eq '^[0-9]+(,[0-9]+)*$'; then
    echo "--versions takes Archicad versions such as 28,29" >&2
    exit 2
fi
if [ "$(id -u)" != "0" ]; then
    echo "Run it as root: sudo bash $0 ${VERSIONS:+--versions $VERSIONS}" >&2
    exit 1
fi

# The newest release: where releases/latest points to, else GitHub's API.
LATEST=$(curl -fsSI --max-time 30 "https://github.com/$REPO/releases/latest" 2>/dev/null \
    | tr -d '\r' | awk 'tolower($1) == "location:" { print $2 }' | tail -n 1 | sed 's|.*/releases/tag/||')
if ! echo "$LATEST" | grep -Eq '^[0-9]+(\.[0-9]+)+$'; then
    LATEST=$(curl -fsS --max-time 30 "https://api.github.com/repos/$REPO/releases/latest" 2>/dev/null \
        | grep -m 1 '"tag_name"' | sed 's/.*"tag_name": *"\([^"]*\)".*/\1/')
fi
if ! echo "$LATEST" | grep -Eq '^[0-9]+(\.[0-9]+)+$'; then
    echo "Could not read the newest Tapir release from GitHub; nothing downloaded. Trying again next run." >&2
    exit 1
fi

INSTALLED=""
TRIED=""
if [ -f "$STATE_FILE" ]; then
    INSTALLED=$(sed -n 's/^installed=//p' "$STATE_FILE" | tail -n 1)
    TRIED=$(sed -n 's/^tried=//p' "$STATE_FILE" | tail -n 1)
fi
TODAY=$(date +%Y-%m-%d)
if [ "$FORCE" = "0" ] && [ "$INSTALLED" = "$LATEST" ]; then
    echo "Tapir $LATEST is installed already: nothing downloaded."
    exit 0
fi
if [ "$FORCE" = "0" ] && [ "$TRIED" = "$LATEST $TODAY" ]; then
    echo "Tapir $LATEST could not be installed today; it is tried again tomorrow. Nothing downloaded."
    exit 1
fi
if ps -axo comm= | grep -Eiq '\.app/Contents/MacOS/ARCHICAD$'; then
    echo "Archicad is open: Tapir $LATEST is installed on a run while it is closed. Nothing downloaded."
    exit 0
fi

mkdir -p "$STATE_DIR"
printf 'installed=%s\ntried=%s %s\n' "$INSTALLED" "$LATEST" "$TODAY" > "$STATE_FILE"

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
echo "Installing Tapir $LATEST..."
DOWNLOAD="https://github.com/$REPO/releases/download/$LATEST"
if ! curl -fsSL --max-time 600 -o "$WORK/TapirInstaller_Mac.zip" "$DOWNLOAD/TapirInstaller_Mac_office.zip" 2>/dev/null \
    && ! curl -fsSL --max-time 600 -o "$WORK/TapirInstaller_Mac.zip" "$DOWNLOAD/TapirInstaller_Mac.zip"; then
    echo "Could not download the installer of Tapir $LATEST; it is tried again tomorrow." >&2
    exit 1
fi
if ! ditto -x -k "$WORK/TapirInstaller_Mac.zip" "$WORK"; then
    echo "Could not unzip the installer of Tapir $LATEST; it is tried again tomorrow." >&2
    exit 1
fi
set -- --console --allUsers
if [ -n "$VERSIONS" ]; then
    set -- "$@" --versions "$VERSIONS"
fi
"$WORK/TapirInstaller.app/Contents/MacOS/TapirInstaller" "$@"
CODE=$?
if [ "$CODE" = "0" ]; then
    printf 'installed=%s\n' "$LATEST" > "$STATE_FILE"
    echo "Tapir $LATEST is installed."
else
    echo "The installer of Tapir $LATEST ended with exit code $CODE; it is tried again tomorrow." >&2
fi
exit "$CODE"
