"""Prepare and finish a manually requested schema check and optional PR merge."""

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory
import time

from check_schema_refinement import git
from generate_gh_input_options import OUTPUT


WORKFLOWS = ("archicad_addon_build_check.yml", "grasshopper_plugin_build_check.yml", "installer_build_check.yml")
BUILD_NAMES = ("generate_docs", "build_win", "build_mac", "build_installer", "build")


def api(repo, path, method="GET", body=None):
    command = ["gh", "api", f"repos/{repo}/{path}", "--method", method]
    data = None
    if body is not None:
        command += ["--input", "-"]
        data = json.dumps(body)
    result = subprocess.run(command, input=data, capture_output=True, text=True, timeout=60)
    if result.returncode:
        raise ValueError(result.stderr.strip())
    return json.loads(result.stdout) if result.stdout else None


def pages(repo, path, key=None):
    page = 1
    result = []
    separator = "&" if "?" in path else "?"
    while True:
        response = api(repo, f"{path}{separator}per_page=100&page={page}")
        items = response[key] if key else response
        result.extend(items)
        if len(items) < 100:
            return result
        page += 1


def request_inputs(event):
    """Read the PR number and explicit merge choice from workflow inputs."""
    number = str(event["inputs"]["pr"])
    merge = str(event["inputs"].get("merge", "false")).lower()
    if not re.fullmatch(r"[1-9][0-9]*", number) or merge not in {"true", "false"}:
        raise ValueError("Expected a positive PR number and merge=true or merge=false.")
    return int(number), merge == "true"


def check_request(repo, event):
    """Authorize a fresh main-branch dispatch and check the selected PR."""
    if os.environ.get("GITHUB_EVENT_NAME") != "workflow_dispatch" or os.environ.get("GITHUB_REF") != "refs/heads/main":
        raise ValueError("Run this workflow manually from main.")
    if int(os.environ.get("GITHUB_RUN_ATTEMPT", "1")) != 1:
        raise ValueError("Start a new workflow run instead of replaying a merge authorization.")
    number, merge = request_inputs(event)
    actor = event["sender"]["login"]
    permission = api(repo, f"collaborators/{actor}/permission")["permission"]
    if permission not in {"write", "maintain", "admin"}:
        raise ValueError("Repository write access is required to run this workflow.")
    pr = api(repo, f"pulls/{number}")
    if pr["state"] != "open" or pr["base"]["ref"] != "main":
        raise ValueError("Expected an open PR targeting main.")
    if merge and not pr["draft"]:
        raise ValueError("Keep the PR draft until this workflow validates it.")
    if merge and any(label["name"] in {"do-not-merge", "needs-maintainer"} for label in pr["labels"]):
        raise ValueError("Remove merge holds before requesting a merge.")
    return pr, merge


def check_builds(repo, head):
    """Require the existing build workflows and checks to pass on this PR commit."""
    for workflow in WORKFLOWS:
        runs = api(repo, f"actions/workflows/{workflow}/runs?head_sha={head}&per_page=1")["workflow_runs"]
        if not runs or runs[0]["status"] != "completed" or runs[0]["conclusion"] != "success":
            raise ValueError(f"{workflow} has not passed on the requested PR head.")
    checks = pages(repo, f"commits/{head}/check-runs?filter=latest", "check_runs")
    for name in BUILD_NAMES:
        if not any(check["name"].split(" ")[0] == name for check in checks):
            raise ValueError(f"Missing build check {name} on the requested PR head.")
    if any(
        check["status"] != "completed" or check["conclusion"] not in {"success", "skipped", "neutral"}
        for check in checks
    ):
        raise ValueError("A check on the PR head is pending or unsuccessful.")
    statuses = api(repo, f"commits/{head}/status")["statuses"]
    if any(status["state"] != "success" for status in statuses):
        raise ValueError("A commit status on the PR head is pending or unsuccessful.")


def check_reviews(repo, number):
    """Block merging for requested changes or unresolved human review threads."""
    latest = {}
    for review in pages(repo, f"pulls/{number}/reviews"):
        if review["state"] in {"APPROVED", "CHANGES_REQUESTED", "DISMISSED"}:
            latest[review["user"]["login"]] = review["state"]
    if "CHANGES_REQUESTED" in latest.values():
        raise ValueError("A reviewer has requested changes.")
    owner, name = repo.split("/")
    cursor = None
    while True:
        query = """query($owner:String!,$name:String!,$number:Int!,$cursor:String) {
          repository(owner:$owner,name:$name) { pullRequest(number:$number) {
            reviewThreads(first:100,after:$cursor) {
              pageInfo { hasNextPage endCursor }
              nodes { isResolved comments(first:1) { nodes { author { __typename } } } }
            }
          } }
        }"""
        payload = {"query": query, "variables": {"owner": owner, "name": name, "number": number, "cursor": cursor}}
        result = subprocess.run(
            ["gh", "api", "graphql", "--input", "-"],
            input=json.dumps(payload),
            text=True,
            capture_output=True,
            timeout=60,
        )
        data = json.loads(result.stdout) if result.returncode == 0 else {}
        if not data.get("data") or data.get("errors"):
            raise ValueError("Could not verify unresolved review threads.")
        threads = data["data"]["repository"]["pullRequest"]["reviewThreads"]
        for thread in threads["nodes"]:
            first = thread["comments"]["nodes"]
            author = first[0]["author"] if first else None
            if not thread["isResolved"] and (author is None or author["__typename"] != "Bot"):
                raise ValueError("Resolve the open human review threads before merging.")
        if not threads["pageInfo"]["hasNextPage"]:
            break
        cursor = threads["pageInfo"]["endCursor"]


def fetch_candidate(repo, number, head):
    """Fetch main and the requested PR commit, rejecting changes seen during fetch."""
    git(Path.cwd(), "fetch", "--no-tags", "origin", "refs/heads/main")
    base = git(Path.cwd(), "rev-parse", "FETCH_HEAD").decode().strip()
    git(Path.cwd(), "fetch", "--no-tags", "origin", f"refs/pull/{number}/head")
    # Read the fetched public PR ref without checking out or executing its files.
    fetched = git(Path.cwd(), "rev-parse", "FETCH_HEAD").decode().strip()
    if fetched != head:
        raise ValueError("The PR head changed. Start a new workflow run.")
    if api(repo, "git/ref/heads/main")["object"]["sha"] != base:
        raise ValueError("Main moved while fetching the candidate. Start a new workflow run.")
    return base


def prepare(repo, event, out):
    """Authorize the dispatch and save the exact commits for comparison."""
    pr, merge = check_request(repo, event)
    head, number = pr["head"]["sha"], pr["number"]
    if merge:
        # A stale generated table fails generate_docs. Gate the actual merge
        # on all builds for the final head, including any generated commit.
        check_reviews(repo, number)
    base = fetch_candidate(repo, number, head)
    if base != os.environ["GITHUB_SHA"]:
        raise ValueError("Main moved while fetching the candidate. Start a new workflow run.")
    # This path is for schema-only source proposals, never workflow/tool changes.
    changed = git(Path.cwd(), "diff", "--no-renames", "--name-only", f"{base}...{head}").decode().splitlines()
    # A previous refresh may have stopped before merging. Validation always
    # regenerates this exact resource and checks its contents before merge.
    if OUTPUT.as_posix() in changed:
        changed.remove(OUTPUT.as_posix())
        if not git(Path.cwd(), "ls-tree", head, OUTPUT.as_posix()).startswith(b"100644 blob "):
            raise ValueError("Expected a regular Grasshopper input options file.")
    allowed = re.compile(r"archicad-addon/Sources/(?:[^/]+\.(?:cpp|hpp)|RFIX/Images/CommonSchemaDefinitions\.json)")
    if not changed or any(not allowed.fullmatch(path) for path in changed):
        raise ValueError("This command accepts only command sources, headers and common schemas, "
                         "optionally accompanied by the generated InputOptions.json.")
    request = {"repo": repo, "number": number, "merge": merge, "base": base, "head": head}
    out.write_text(json.dumps(request), encoding="utf-8")
    api(
        repo,
        f"issues/{number}/comments",
        "POST",
        {
            "body": f"Validating PR head `{head}` against main `{base}`. "
            f"[Action run]({os.environ['GITHUB_SERVER_URL']}/{repo}/actions/runs/{os.environ['GITHUB_RUN_ID']})."
        },
    )


def set_draft(repo, number, draft):
    """Change readiness only after validation, or restore draft after failure."""
    command = ["gh", "pr", "ready", str(number), "--repo", repo]
    if draft:
        command.append("--undo")
    result = subprocess.run(command, capture_output=True, text=True, timeout=60)
    if result.returncode:
        raise ValueError(result.stderr.strip() or result.stdout.strip())


def merge_draft(repo, number, base, head):
    """Mark a validated draft ready and request its pinned-head merge."""
    try:
        set_draft(repo, number, False)
        pr = api(repo, f"pulls/{number}")
        if pr["head"]["sha"] != head:
            raise ValueError("The PR head changed after validation.")
        if pr.get("merged"):
            return pr["merge_commit_sha"]
        if pr["state"] != "open" or pr["draft"] or pr["base"]["ref"] != "main":
            raise ValueError("The PR is no longer ready to merge into main.")
        if any(label["name"] in {"do-not-merge", "needs-maintainer"} for label in pr["labels"]):
            raise ValueError("A merge hold was added after validation.")
        # GitHub pins the head, but cannot atomically pin main.
        if api(repo, "git/ref/heads/main")["object"]["sha"] != base:
            raise ValueError("Main changed before merging. Start a new workflow run.")
        result = api(repo, f"pulls/{number}/merge", "PUT", {"sha": head, "merge_method": "merge"})
        if not result or not result.get("merged"):
            raise ValueError("GitHub did not merge the pull request.")
        return result["sha"]
    except (KeyError, OSError, ValueError, subprocess.TimeoutExpired):
        try:
            pr = api(repo, f"pulls/{number}")
            if pr.get("merged") and pr["head"]["sha"] == head:
                return pr["merge_commit_sha"]
            if pr["state"] == "open" and not pr["draft"]:
                set_draft(repo, number, True)
        except (KeyError, OSError, ValueError, subprocess.TimeoutExpired) as error:
            print(f"::warning::Could not restore draft status; check PR #{number}: {error}")
        raise


def options_commit(tree, head, base, text):
    """Build the validated merge plus exactly one generated file without a checkout."""
    data = json.loads(text)
    if set(data) != {"commands", "lists", "settings"} or not all(isinstance(v, dict) for v in data.values()):
        raise ValueError("Invalid generated Grasshopper options.")
    root = Path.cwd()
    with TemporaryDirectory() as tmp:
        env = dict(os.environ, GIT_INDEX_FILE=str(Path(tmp) / "index"))
        path = Path(tmp) / "options.json"
        path.write_bytes(text.encode("utf-8"))
        blob = git(root, "hash-object", "-w", "--no-filters", str(path)).decode().strip()
        git(root, "read-tree", tree, env=env)
        git(root, "update-index", "--cacheinfo", f"100644,{blob},{OUTPUT.as_posix()}", env=env)
        updated = git(root, "write-tree", env=env).decode().strip()
    if git(root, "diff", "--name-only", tree, updated).decode().splitlines() != [OUTPUT.as_posix()]:
        raise ValueError("Expected only the Grasshopper options to change.")
    # Include main as a parent so builds see the exact combined schemas and
    # future refinements generate against the last merged table.
    sha = git(root, "-c", "user.name=github-actions[bot]", "-c",
              "user.email=41898282+github-actions[bot]@users.noreply.github.com",
              "commit-tree", updated, "-p", head, "-p", base,
              "-m", "Refresh Grasshopper input options for the validated schemas").decode().strip()
    return sha, updated


def refresh_options(repo, pr, base, tree, text, push_token):
    """Fast-forward only a same-repository draft. A token push needs explicit builds."""
    source = pr["head"]
    branch = source["ref"]
    if (source.get("repo") or {}).get("full_name") != repo or not branch.startswith("schema/"):
        raise ValueError("Regenerate InputOptions.json manually for forks or branches outside schema/.")
    head, updated = options_commit(tree, source["sha"], base, text)
    # A token with workflow permission may only carry workflows already on main.
    root = Path.cwd()
    if git(root, "diff", "--name-only", base, head, "--", ".github/workflows"):
        raise ValueError("Refusing to push workflows that differ from validated main.")
    relay = bool(git(root, "diff", "--name-only", source["sha"], head, "--", ".github/workflows"))
    if relay and not push_token:
        raise ValueError("Update the draft from main first or configure STEWARD_MERGE_TOKEN.")
    if fetch_candidate(repo, pr["number"], source["sha"]) != base:
        raise ValueError("Main changed before refreshing Grasshopper options.")
    git(Path.cwd(), "-c", "credential.helper=", "-c", "credential.helper=!gh auth git-credential",
        "push", "origin", f"{head}:refs/heads/{branch}",
        env=dict(os.environ, GH_TOKEN=push_token) if relay else None)
    print(f"Refreshed InputOptions.json on {head}. Waiting for new checks.", flush=True)
    # The steward push triggers pull_request builds. GITHUB_TOKEN pushes do not.
    if not relay:
        for workflow in WORKFLOWS:
            api(repo, f"actions/workflows/{workflow}/dispatches", "POST", {"ref": branch})
    deadline = time.monotonic() + 3600
    while time.monotonic() < deadline:
        current = api(repo, f"pulls/{pr['number']}")["head"]["sha"]
        if current not in (source["sha"], head):
            raise ValueError("The PR head changed during the generated options build.")
        if api(repo, "git/ref/heads/main")["object"]["sha"] != base:
            raise ValueError("Main changed before merging. Start a new workflow run.")
        pending = current != head
        for workflow in WORKFLOWS:
            runs = api(repo, f"actions/workflows/{workflow}/runs?head_sha={head}&per_page=1")["workflow_runs"]
            if not runs or runs[0]["status"] != "completed":
                pending = True
            elif runs[0]["conclusion"] != "success":
                raise ValueError(f"{workflow} failed on the refreshed draft.")
        if not pending:
            return head, updated
        time.sleep(30)
    raise ValueError("Timed out waiting for builds on the refreshed draft.")


def finish(repo, event, request_path, report_path, push_token=""):
    """Verify the saved comparison, then report it or request a GitHub merge."""
    request = json.loads(request_path.read_text(encoding="utf-8"))
    report = json.loads(report_path.read_text(encoding="utf-8"))
    pr, merge = check_request(repo, event)
    number = pr["number"]
    if request["repo"] != repo or request["number"] != number or merge != request["merge"]:
        raise ValueError("The request no longer matches this run.")
    base, head = request["base"], request["head"]
    if (report["base"], report["head"]) != (base, head) or report["structural_differences"]:
        raise ValueError("The schema comparison did not pass for the requested commits.")
    if pr["head"]["sha"] != head or fetch_candidate(repo, number, head) != base:
        raise ValueError("The base or PR head changed during validation. Start a new workflow run.")
    summary = (
        f"Schema contracts match for {report['commands']} commands and {report['definitions']} "
        f"existing definitions. {len(report['annotation_differences'])} annotation differences. "
        f"Added definitions: {', '.join(report['added_definitions']) or 'none'}. "
        f"[Full report and logs]({os.environ['GITHUB_SERVER_URL']}/{repo}/actions/runs/"
        f"{os.environ['GITHUB_RUN_ID']}). "
    )
    options = report["input_options"]
    if not merge:
        api(
            repo,
            f"issues/{number}/comments",
            "POST",
            {"body": summary + ("InputOptions.json would be refreshed. " if options is not None else "")
             + "Check-only run. No merge was requested."},
        )
        return
    check_reviews(repo, number)
    tree = git(Path.cwd(), "merge-tree", "--write-tree", base, head).decode().splitlines()[0]
    if tree != report["tree"]:
        raise ValueError("The merge tree differs from the validated tree.")
    if options is not None:
        head, tree = refresh_options(repo, pr, base, tree, options, push_token)
        pr, _ = check_request(repo, event)
        if pr["head"]["sha"] != head or fetch_candidate(repo, number, head) != base:
            raise ValueError("The base or PR head changed during validation. Start a new workflow run.")
        if git(Path.cwd(), "merge-tree", "--write-tree", base, head).decode().splitlines()[0] != tree:
            raise ValueError("The refreshed tree differs from the validated tree.")
        check_reviews(repo, number)
        Path("schema-refresh.json").write_text(json.dumps({**request, "refreshed": head}), encoding="utf-8")
        summary += f"Regenerated InputOptions.json on `{head}`. "
    check_builds(repo, head)
    if api(repo, "git/ref/heads/main")["object"]["sha"] != base:
        raise ValueError("Main changed before merging. Start a new workflow run.")
    commit = merge_draft(repo, number, base, head)
    print(f"Merged {commit}", flush=True)
    # Publication has succeeded. A later notification failure must not report
    # that the merge failed or encourage replaying the merge request.
    followups = [(f"issues/{number}/comments", {"body": summary + f"Merged as `{commit}`."})]
    # GITHUB_TOKEN merges do not trigger main's normal push workflows.
    followups.extend(
        (f"actions/workflows/{workflow}/dispatches", {"ref": "main"}) for workflow in (*WORKFLOWS, "api_coverage.yml")
    )
    for path, body in followups:
        try:
            api(repo, path, "POST", body)
        except ValueError as error:
            print(f"::warning::Merged {commit}, but {path} failed: {error}")


def main():
    push_token = os.environ.pop("SCHEMA_PUSH_TOKEN", "")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation", choices=["prepare", "finish", "failure"])
    parser.add_argument("--request", type=Path, default=Path("schema-request.json"))
    parser.add_argument("--report", type=Path, default=Path("schema-report.json"))
    args = parser.parse_args()
    repo = os.environ["GITHUB_REPOSITORY"]
    event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text(encoding="utf-8"))
    try:
        if args.operation == "prepare":
            prepare(repo, event, args.request)
        elif args.operation == "finish":
            finish(repo, event, args.request, args.report, push_token)
        else:
            if not args.request.exists():
                print("No prepared request. See the failed preparation step.")
                return 0
            differences = []
            if args.report.exists():
                differences = json.loads(args.report.read_text(encoding="utf-8")).get("structural_differences", [])
            detail = ""
            if differences:
                detail = "\n\nSchema differences (first 20):\n" + "\n".join(
                    f"- `{difference.replace('`', '')}`" for difference in differences[:20]
                )
            api(
                repo,
                f"issues/{json.loads(args.request.read_text(encoding='utf-8'))['number']}/comments",
                "POST",
                {
                    "body": "Schema validation or merge stopped. "
                    f"[Action run]({os.environ['GITHUB_SERVER_URL']}/{repo}/actions/runs/{os.environ['GITHUB_RUN_ID']}) "
                    "contains the failure and any generated schema report. "
                    "If the base or PR head moved, start a new workflow run to validate the new candidate." + detail
                },
            )
    except (KeyError, OSError, ValueError, subprocess.TimeoutExpired) as error:
        print(str(error), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
