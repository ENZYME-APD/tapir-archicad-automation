#!/usr/bin/env bash
# Cancels the build checks still queued or running on the branch of a merged or
# closed pull request, whatever started them (#4445): nobody needs them, and they
# hold runners other pull requests wait for. The `concurrency` of the build checks
# only cancels a run when a newer one of the same pull request or branch starts.
#
#   cancel_pr_builds.sh <pull request number>    (REPO and GH_TOKEN in the environment)
#
# Never a run on main, of another branch, of a fork's branch of the same name, of
# a commit pushed after the close, or of a branch another open pull request uses.
set -euo pipefail
pr=$1
[[ "$pr" =~ ^[0-9]+$ ]] || { echo "::error::'$pr' is not a pull request number."; exit 1; }

# Right after a merge GitHub may still say open for a moment.
for try in 1 2 3; do
  info=$(gh api "repos/$REPO/pulls/$pr")
  [ "$(jq -r .state <<<"$info")" = open ] && [ "$try" -lt 3 ] || break
  sleep 3
done
if [ "$(jq -r .state <<<"$info")" != closed ]; then
  echo "#$pr is open: its builds stay."; exit 0
fi
if [ "$(jq -r '.head.repo.full_name // ""' <<<"$info")" != "$REPO" ]; then
  echo "#$pr comes from a fork: its builds stay."; exit 0
fi
branch=$(jq -r .head.ref <<<"$info")
sha=$(jq -r .head.sha <<<"$info")
closed=$(jq -r .closed_at <<<"$info")
if [ "$branch" = main ] || [ "$branch" = "$(jq -r .base.repo.default_branch <<<"$info")" ]; then
  echo "#$pr has main as its head: its builds stay."; exit 0
fi
others=$(gh api -X GET "repos/$REPO/pulls" -f state=open -f head="${REPO%/*}:$branch" -f per_page=100 \
  | jq --arg repo "$REPO" --arg b "$branch" '[.[] | select(.head.ref == $b and .head.repo.full_name == $repo)] | length')
if [ "$others" -gt 0 ]; then
  echo "Another open pull request uses $branch: its builds stay."; exit 0
fi

cancelled=0
for workflow in archicad_addon_build_check.yml grasshopper_plugin_build_check.yml installer_build_check.yml; do
  ids=$(gh api -X GET "repos/$REPO/actions/workflows/$workflow/runs" -f branch="$branch" -f per_page=100 \
    | jq -r --arg repo "$REPO" --arg b "$branch" --arg sha "$sha" --arg closed "$closed" '.workflow_runs[]
        | select(.status != "completed" and .head_branch == $b and .head_repository.full_name == $repo
                 and (.head_sha == $sha or .created_at <= $closed)) | .id') \
    || { echo "::warning::could not read the runs of $workflow on $branch"; continue; }
  for id in $ids; do
    # One that ended meanwhile refuses it: nothing to do then.
    if gh api -X POST "repos/$REPO/actions/runs/$id/cancel" >/dev/null 2>&1; then
      echo "cancelled $workflow run $id on $branch"
      cancelled=$((cancelled + 1))
    else
      echo "::warning::could not cancel $workflow run $id"
    fi
  done
done
echo "#$pr is closed: $cancelled build run(s) on $branch cancelled."
