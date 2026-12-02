#!/bin/bash
# Double-click this file in Finder to start the Tapir test runner on macOS.
# The first time, it asks a few questions (setup); after that it opens the runner's window.
cd "$(dirname "$0")" || exit 1

PY=""
for candidate in /Library/Frameworks/Python.framework/Versions/Current/bin/python3 /opt/homebrew/bin/python3 /usr/local/bin/python3 python3; do
    if command -v "$candidate" >/dev/null 2>&1 &&
       "$candidate" -c "import sys, tkinter; sys.exit(0 if sys.version_info >= (3, 10) else 1)" >/dev/null 2>&1; then
        PY="$candidate"
        break
    fi
done

if [ -z "$PY" ]; then
    echo
    echo " Python 3.10 or newer, with its window toolkit (tkinter), is needed and was not found."
    echo
    echo " The download page opens now. Download the latest Python for macOS, run the"
    echo " installer, then double-click this file again. (Homebrew's Python works too"
    echo " after: brew install python-tk)"
    echo
    open "https://www.python.org/downloads/macos/"
    read -r -p " Press Return to close this window. " _
    exit 1
fi

if [ ! -f "$HOME/.local/share/TapirRunner/runner.json" ]; then
    echo " First start: a few questions to set up the runner."
    echo
    if ! "$PY" tapir_test_runner.py setup; then
        echo
        echo " Setup did not finish. Read the message above, then double-click this file again."
        read -r -p " Press Return to close this window. " _
        exit 1
    fi
    echo
    echo " Setup is done. Opening the runner's window ..."
    sleep 3
fi

nohup "$PY" tapir_test_runner.py gui >/dev/null 2>&1 &
exit 0
