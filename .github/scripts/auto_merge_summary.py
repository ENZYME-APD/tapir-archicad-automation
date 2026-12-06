"""The run summary of claude_auto_merge.yml: what each open pull request is
and what the pass decided about it.

    python3 auto_merge_summary.py <mode> <log> <pr list>

<log> is the output of auto_merge.sh, <pr list> the PR_LIST file it wrote.
<mode> is
  list   the PR Smasher's first job: every open pull request, the ones
         ready to merge first; writes `ready=<numbers>` to GITHUB_OUTPUT
  smash  the PR Smasher's second job: what it merged of the approved list
  auto   an ordinary run: the same table as `list`
The markdown goes to GITHUB_STEP_SUMMARY (stdout without it). Standard
library only.
"""

import json
import os
import re
import sys

OUTCOME = re.compile(r"^(skip: |would merge: |merged at )(.*)$")
GROUP = re.compile(r"^::group::PR #(\d+)\s*$")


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
    by_number = {pr["number"]: pr for pr in prs}
    outcomes = read_outcomes(log_path) if os.path.exists(log_path) else {}

    out = []
    ready_numbers = []
    if mode in ("list", "auto"):
        ready, merged, skipped, unseen = [], [], [], []
        for pr in prs:
            kind, reason = outcomes.get(pr["number"], ("unseen", "not looked at: the run stopped before it"))
            if kind == "ready":
                ready.append((pr, reason))
            elif kind == "merged":
                merged.append((pr, reason))
            elif kind == "skip":
                skipped.append((pr, reason))
            else:
                unseen.append((pr, reason))
        ready_numbers = [pr["number"] for pr, _ in ready]
        title = "PR Smasher: the list to approve" if mode == "list" else "Auto Merge"
        out.append(f"## {title}\n")
        parts = [f"**{len(prs)}** open pull requests"]
        if mode == "list":
            parts.append(f"**{len(ready)}** ready to merge")
        else:
            parts.append(f"**{len(merged)}** merged")
            if ready:
                parts.append(f"**{len(ready)}** would be merged (dry run)")
        parts.append(f"**{len(skipped)}** not ready")
        if unseen:
            parts.append(f"**{len(unseen)}** not looked at")
        out.append(": ".join([parts[0], ", ".join(parts[1:])]) + ".\n")
        if mode == "list":
            if ready:
                out.append(
                    "To merge them, open **Review deployments** at the top of this run, choose "
                    "`pr-smasher`, and press **Approve and deploy**. To leave some out, type their "
                    "numbers in the comment first (for example `3584 3552`). Every gate is checked "
                    "again before each merge. **Reject** merges nothing.\n"
                )
            else:
                out.append("Nothing is ready to merge, so there is nothing to approve.\n")
        if merged:
            out.append(f"### Merged ({len(merged)})\n")
            out.append(table(merged, repo, False) + "\n")
        if ready:
            heading = "Ready to merge" if mode == "list" else "Would be merged"
            out.append(f"### {heading} ({len(ready)})\n")
            out.append(table(ready, repo, False) + "\n")
        if skipped:
            skipped.sort(key=lambda row: (row[1].split(" ")[:3], -row[0]["number"]))
            out.append(f"<details><summary><b>Not ready ({len(skipped)})</b></summary>\n")
            out.append(table(skipped, repo, True) + "\n")
            out.append("</details>\n")
        if unseen:
            out.append(f"### Not looked at ({len(unseen)})\n")
            out.append(table(unseen, repo, True) + "\n")
    else:  # smash
        approved = [int(n) for n in os.environ.get("APPROVED", "").split()]
        excluded = {int(n) for n in os.environ.get("EXCLUDED", "").split()}
        merged, refused, left_out = [], [], []
        for number in approved:
            pr = by_number.get(number, {"number": number, "title": "", "author": ""})
            kind, reason = outcomes.get(number, ("gone", "no longer open"))
            if number in excluded:
                left_out.append((pr, "left out by the approver"))
            elif kind == "merged":
                merged.append((pr, reason))
            else:
                refused.append((pr, reason))
        out.append("## PR Smasher: merged\n")
        out.append(
            f"**{len(approved)}** approved: **{len(merged)}** merged, "
            f"**{len(left_out)}** left out, **{len(refused)}** not merged.\n"
        )
        if merged:
            out.append(f"### Merged ({len(merged)})\n")
            out.append(table(merged, repo, False) + "\n")
        if refused:
            out.append(f"### Not merged ({len(refused)})\n")
            out.append(table(refused, repo, True) + "\n")
        if left_out:
            out.append(f"### Left out ({len(left_out)})\n")
            out.append(table(left_out, repo, False) + "\n")

    text = "\n".join(out) + "\n"
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write(text)
    else:
        sys.stdout.write(text)
    output = os.environ.get("GITHUB_OUTPUT")
    if output and mode == "list":
        with open(output, "a", encoding="utf-8") as f:
            f.write(f"ready={' '.join(str(n) for n in ready_numbers)}\n")
    elif mode == "list":
        print(f"ready={' '.join(str(n) for n in ready_numbers)}")


if __name__ == "__main__":
    main()
