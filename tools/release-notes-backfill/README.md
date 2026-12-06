# Release notes backfill

The notes of every past release rewritten in the short format of `tools/release_notes.py`
(CLAUDE.md, "Release notes"): up to ten lines of what's new, up to three fixes, the new commands
folded, thanks and the compare link. The installer links and the code signing line of each release
are kept.

- `new/<tag>.md`: the new notes of each release.
- `old/<tag>.md`: the notes as they were, to put them back.

`.github/workflows/rewrite_release_notes.yml` writes them to the releases (run by hand, dry run
by default). Once the notes are on the releases, this folder and the workflow can be deleted.
