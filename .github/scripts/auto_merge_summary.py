"""The run summary of claude_auto_merge.yml: what each open pull request is
and what the pass decided about it.

    python3 auto_merge_summary.py <mode> <log> <pr list>

<log> is the output of auto_merge.sh, <pr list> the PR_LIST file it wrote.
<mode> is `list` for a PR Smasher dry run (the list a person then merges),
`smash` for a PR Smasher run that merges, and `auto` for any other run.
The markdown goes to GITHUB_STEP_SUMMARY (stdout without it). Standard
library only.
"""

import json
import os
import re
import sys

OUTCOME = re.compile(r"^(skip: |would merge: |merged at )(.*)$")
GROUP = re.compile(r"^::group::PR #(\d+)\s*$")
CAP = re.compile(r"^daily-cap: (\d+) of (\d+) ")


def read_cap(log_path):
    """(merged today, cap) from the last daily-cap line of auto_merge.sh's output, or None."""
    cap = None
    with open(log_path, encoding="utf-8", errors="replace") as log:
        for line in log:
            found = CAP.match(line)
            if found:
                cap = (int(found.group(1)), int(found.group(2)))
    return cap


def read_outcomes(log_path):
    """{number: (kind, reason)} from the groups of auto_merge.sh's output."""
    outcomes = {}
    current = None
    detail_of = None
    with open(log_path, encoding="utf-8", errors="replace") as log:
        for raw in log:
            line = raw.rstrip("\n")
            group = GROUP.match(line)
            if group:
                current = int(group.group(1))
                detail_of = None
                continue
            if line.startswith("::endgroup::"):
                current = None
                detail_of = None
                continue
            if current is None:
                continue
            outcome = OUTCOME.match(line)
            if outcome:
                kind = {"skip: ": "skip", "would merge: ": "ready", "merged at ": "merged"}[outcome.group(1)]
                outcomes[current] = [kind, outcome.group(2).strip()]
                # A reason ending in ':' is followed by its list (the checks
                # that are not green, the critical paths touched).
                detail_of = current if outcome.group(2).rstrip().endswith(":") else None
                continue
            if detail_of is not None and line.strip() and not line.startswith("::"):
                reason = outcomes[detail_of][1]
                if reason.count(";") < 3:
                    sep = " " if reason.endswith(":") else "; "
                    outcomes[detail_of][1] = reason + sep + line.strip()
                else:
                    detail_of = None
    return {number: tuple(value) for number, value in outcomes.items()}


def cell(text):
    return str(text).replace("|", "\\|").replace("\n", " ").strip()


def link(number, repo):
    return f"[#{number}](https://github.com/{repo}/pull/{number})"


def table(rows, repo, with_reason):
    head = "| Pull request | Title | Author |" + (" Why not |" if with_reason else "")
    rule = "|---|---|---|" + ("---|" if with_reason else "")
    lines = [head, rule]
    for pr, reason in rows:
        row = f"| {link(pr['number'], repo)} | {cell(pr.get('title', ''))} | {cell(pr.get('author', ''))} |"
        if with_reason:
            row += f" {cell(reason)} |"
        lines.append(row)
    return "\n".join(lines)


def main():
    mode, log_path, list_path = sys.argv[1:4]
    repo = os.environ.get("REPO", "")
    try:
        with open(list_path, encoding="utf-8") as f:
            prs = json.load(f)
    except (OSError, ValueError):
        prs = []
    outcomes = read_outcomes(log_path) if os.path.exists(log_path) else {}

    merged, ready, left_out, skipped, unseen = [], [], [], [], []
    for pr in prs:
        kind, reason = outcomes.get(pr["number"], ("unseen", "not looked at: the run stopped before it"))
        if kind == "merged":
            merged.append((pr, reason))
        elif kind == "ready":
            ready.append((pr, reason))
        elif kind == "skip" and reason.startswith("left out by"):
            left_out.append((pr, reason))
        elif kind == "skip":
            skipped.append((pr, reason))
        else:
            unseen.append((pr, reason))

    title = {"list": "PR Smasher: what it would merge", "smash": "PR Smasher"}.get(mode, "Auto Merge")
    counts = [f"**{len(merged)}** merged"] if merged or mode == "smash" else []
    if ready:
        counts.append(f"**{len(ready)}** ready to merge")
    if left_out:
        counts.append(f"**{len(left_out)}** left out")
    counts.append(f"**{len(skipped)}** not ready")
    if unseen:
        counts.append(f"**{len(unseen)}** not looked at")
    out = [f"## {title}\n", f"**{len(prs)}** open pull requests: " + ", ".join(counts) + ".\n"]
    cap = read_cap(log_path) if os.path.exists(log_path) else None
    if cap:
        done, most = cap
        out.append(
            f"Bot pull requests merged today (UTC): **{done}** of at most {most} (`BOT_AUTO_MERGE_MAX_PER_DAY`)"
            + (": **the daily cap is reached**; the others wait for tomorrow or a person.\n" if done >= most else ".\n")
        )
    if mode == "list":
        if ready:
            out.append(
                "Nothing was merged (dry run). To merge them, run the workflow again with "
                "**PR Smasher** ticked and **Dry run** not ticked; to keep some out, type their "
                "numbers in **leave_out** (for example `3584 3552`). Every gate is checked again "
                "before each merge.\n"
            )
        else:
            out.append("Nothing is ready to merge.\n")
    sections = [
        ("Merged", merged, False, False),
        ("Ready to merge" if mode == "list" else "Would be merged (dry run)", ready, False, False),
        ("Left out", left_out, False, False),
        ("Not ready", skipped, True, True),
        ("Not looked at", unseen, True, False),
    ]
    for heading, rows, with_reason, folded in sections:
        if not rows:
            continue
        if folded:
            rows.sort(key=lambda row: (row[1].split(" ")[:3], -row[0]["number"]))
            out.append(f"<details><summary><b>{heading} ({len(rows)})</b></summary>\n")
        else:
            out.append(f"### {heading} ({len(rows)})\n")
        out.append(table(rows, repo, with_reason) + "\n")
        if folded:
            out.append("</details>\n")

    text = "\n".join(out) + "\n"
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write(text)
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
