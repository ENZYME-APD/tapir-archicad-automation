#!/usr/bin/env bash
# The pass of claude_auto_merge.yml over the open pull requests: its gates
# and its merge. Both of its jobs run this file from the workflow's own
# commit (see the workflow for the environment it reads).
#
# Besides the workflow's own settings it reads:
#   EXCLUDE  pull request numbers not to merge (the PR Smasher's leave_out)
#   PR_LIST  a file to write the open pull requests' numbers, titles,
#            authors and branches to, for the run's summary
#   GUARDRAILS  tools/check_guardrails.py of the workflow's own commit
#            (default: that path under the working directory)
# Each pull request's lines are a ::group::PR #<n> of the output; its
# outcome is its last line that starts with "skip:", "would merge:" or
# "merged at" (auto_merge_summary.py reads them so).
set -euo pipefail

# Keeps the digits of a list of pull request numbers ("#3584, 3552" ->
# " 3584 3552 "), with a space at both ends for a whole-word match.
numberList() {
  local out=" " n
  for n in $(tr -c '0-9' ' ' <<<"${1:-}"); do out+="$n "; done
  printf '%s' "$out"
}
EXCLUDE=$(numberList "${EXCLUDE:-}")

# Anything matching this runs with repository credentials or produces
# the signed binaries, so a pull request touching it is never merged
# automatically, whoever wrote it. Build definitions are included
# because the release job executes them while signing - a CMake or
# MSBuild file reaches the pipeline on the next tag push just as
# surely as a script under Tools/. Sources are globbed in CMake, so
# an ordinary command addition does not touch these. The installer
# sources are included because the Windows installer is code signed
# (SignPath Foundation) and runs elevated: its code and build scripts
# must have a human review before they reach a signing request.
# archicad-addon/devkits.json picks the DevKits the release builds
# and signs with. The one exception is the bot's own new Archicad
# version pull request (archicad_devkit_update.yml), which may only
# append entries to it - see devkits_appended below.
PROTECTED='^\.github/|^archicad-addon/Tools/|^archicad-addon/Installer/|^tools/|^archicad-addon/devkits\.json$|CMakeLists\.txt$|\.cmake$|\.csproj$'

# True when the head's devkits.json is main's with new Archicad
# versions appended and nothing else changed: the same entries in the
# same order, then ascending versions above them, each with an
# NN.NNNN release of its own version (the download URL is always a
# GRAPHISOFT/archicad-api-devkit release, so a release that does not
# exist fails the builds), and the branch named after the newest one
# as archicad_devkit_update.yml names it.
devkits_appended () {
  local head_oid=$1 head_name=$2 base_json head_json
  base_json=$(gh api -H 'Accept: application/vnd.github.raw' \
    "repos/$REPO/contents/archicad-addon/devkits.json?ref=main") || return 1
  head_json=$(gh api -H 'Accept: application/vnd.github.raw' \
    "repos/$REPO/contents/archicad-addon/devkits.json?ref=$head_oid") || return 1
  jq -en --argjson base "$base_json" --argjson head "$head_json" --arg branch "$head_name" '
    ($base.devkits | length) as $n
    | $head.devkits as $h
    | ($h | length) > $n
      and ($head | del(.devkits)) == ($base | del(.devkits))
      and $h[:$n] == $base.devkits
      and ([range($n; $h | length) as $i | $h[$i] as $e
            | ($e | type) == "object" and ($e | keys) == ["archicad", "release"]
              and ($e.archicad | type) == "number" and $e.archicad == ($e.archicad | floor)
              and $e.archicad <= 99 and $e.archicad > $h[$i - 1].archicad
              and ($e.release | type) == "string"
              and ($e.release | test("^" + ($e.archicad | tostring) + "\\.[0-9]{4}$"))] | all)
      and $branch == "claude/devkit-\($h[-1].archicad)-\($h[-1].release)"
  ' >/dev/null
}

# Every open pull request with everything the gates read that comes
# without a call of its own: draft, labels, author, branches, and
# every check run and commit status on its head. One GraphQL query
# per 25 pull requests, a few points each of GraphQL's own limit
# however many are open, so every run looks at all of them again and
# none is left behind. Only those that pass these gates cost further
# calls (the diff, the tries by hand, the threads, the author's access,
# the merge).
# The check runs are read from the head's check suites, not from the
# status check rollup: the rollup leaves out the suites of
# workflow_dispatch runs, which is how claude_bot_pr_steward.yml
# builds the bot's pull requests, so every bot pull request looked
# unbuilt. A head with more suites or runs than the query reads is
# read over REST instead.
query='
  query($owner: String!, $name: String!, $endCursor: String) {
    rateLimit { cost remaining }
    repository(owner: $owner, name: $name) {
      pullRequests(states: OPEN, baseRefName: "main", first: 25, after: $endCursor,
                   orderBy: {field: CREATED_AT, direction: DESC}) {
        pageInfo { hasNextPage endCursor }
        nodes {
          number title isDraft mergeable baseRefName headRefName headRefOid isCrossRepository body
          author { login __typename }
          labels(first: 50) { nodes { name } }
          commits(last: 1) { nodes { commit { oid
            status { contexts { context state description createdAt } }
            checkSuites(last: 10) { totalCount nodes {
              workflowRun { workflow { name } }
              checkRuns(last: 50) { totalCount nodes { name status conclusion startedAt } } } } } } }
        }
      }
    }
  }'
# 25 pull requests per page: with their check suites and runs, a page
# of 100 took GitHub too long and failed with HTTP 502. A failed read
# is tried again twice before the run gives up.
pages=""
for try in 1 2 3; do
  if out=$(gh api graphql --paginate -F owner="${REPO%/*}" -F name="${REPO#*/}" -f query="$query"); then
    pages=$(jq -s '.' <<<"$out")
    break
  fi
  echo "::warning::reading the open pull requests failed (try $try of 3)"
  [ "$try" -eq 3 ] || sleep $((try * 20))
done
if [ -z "$pages" ]; then
  echo "::error::could not read the open pull requests"
  exit 1
fi
prs=$(jq '[.[].data.repository.pullRequests.nodes[]]' <<<"$pages")

# Whether a bot pull request changes the expectations of a check that main
# already has: each such file against its copy at the merge base, by
# tools/check_guardrails.py --any-change (a row changed or removed, a new
# expectAny or gate, a removed step, a deleted file; new rows are fine).
# Prints one line per finding; fails when it cannot tell, which skips the
# pull request (fail closed). A new check file is not compared.
GUARDRAILS=${GUARDRAILS:-tools/check_guardrails.py}
changed_check_expectations () {
  local pr=$1 head=$2 base files dir status name prev out rc
  [ -f "$GUARDRAILS" ] || return 1
  base=$(gh api "repos/$REPO/compare/main...$head" --jq '.merge_base_commit.sha') || return 1
  files=$(gh api --paginate "repos/$REPO/pulls/$pr/files?per_page=100" \
    --jq '.[] | select(.status != "added") | (.previous_filename // .filename) as $old
          | select($old | test("^archicad-addon/Test/checks/[^/]+\\.json$"))
          | [.status, .filename, $old] | @tsv') || return 1
  dir=$(mktemp -d)
  while IFS=$'\t' read -r status name prev; do
    [ -n "$name" ] || continue
    gh api -H 'Accept: application/vnd.github.raw' "repos/$REPO/contents/$prev?ref=$base" > "$dir/base.json" || { rm -rf "$dir"; return 1; }
    rm -f "$dir/head.json"
    if [ "$status" != "removed" ]; then
      gh api -H 'Accept: application/vnd.github.raw' "repos/$REPO/contents/$name?ref=$head" > "$dir/head.json" || { rm -rf "$dir"; return 1; }
    fi
    rc=0
    out=$(python3 -I "$GUARDRAILS" --compare "$dir/base.json" "$dir/head.json" --any-change) || rc=$?
    if [ "$rc" -ne 0 ]; then
      grep '^::error::' <<<"$out" | sed "s|^::error::$dir/head.json|$name|" || echo "$name: could not be compared"
    fi
  done <<<"$files"
  rm -rf "$dir"
}

# A bot pull request held because it changes an existing check's
# expectations is held for a person, and the run's log is not where a
# person looks: so it gets the label CHECK_CHANGE_LABEL and, once per head
# commit, a comment naming the findings (the marker
# <!-- check-change-review: <head> --> keeps a later run from saying it
# again). A failure here only warns: the pull request is held either way.
# The findings quote step names of the pull request's own check files, so
# an @ in them gets a zero-width space after it and mentions nobody. A dry
# run changes nothing.
CHECK_CHANGE_LABEL=check-change-review
checkChangeLabelReady=false
flag_check_change () {
  local pr=$1 head=$2 findings=$3 pj=$4 said body
  [ "${DRY_RUN:-}" = "true" ] && return 0
  if ! jq -e --arg l "$CHECK_CHANGE_LABEL" '[.labels.nodes[].name] | index($l) != null' <<<"$pj" >/dev/null; then
    if [ "$checkChangeLabelReady" != "true" ]; then
      gh api "repos/$REPO/labels/$CHECK_CHANGE_LABEL" >/dev/null 2>&1 \
        || gh api "repos/$REPO/labels" -f name="$CHECK_CHANGE_LABEL" -f color=fbca04 \
             -f description="A bot pull request that changes an existing check's expectations: a person merges it" >/dev/null 2>&1 \
        || true
      checkChangeLabelReady=true
    fi
    gh api "repos/$REPO/issues/$pr/labels" -f "labels[]=$CHECK_CHANGE_LABEL" >/dev/null \
      && echo "labelled $CHECK_CHANGE_LABEL" \
      || echo "::warning::could not label #$pr $CHECK_CHANGE_LABEL"
  fi
  if ! said=$(gh api --paginate "repos/$REPO/issues/$pr/comments?per_page=100" \
       --jq ".[] | select(.user.login == \"github-actions[bot]\" and (.body | contains(\"<!-- check-change-review: $head -->\"))) | .id"); then
    echo "::warning::could not read the comments of #$pr"
    return 0
  fi
  [ -z "$said" ] || return 0
  body="<!-- check-change-review: $head -->
Auto-merge leaves this pull request to a person: at ${head:0:7} it changes what a check \`main\` already has expects, and a check changed to pass proves nothing (CLAUDE.md, *Checks: never weaken to pass*).

$(printf '%s\n' "$findings" | head -n 20 | sed -e 's/^/- /' -e 's/@/@\xe2\x80\x8b/g')

A maintainer looks at each: when the old expectation was wrong (it relied on what the project happened to hold, say) and the new one still proves what the check is for, they merge this by hand; otherwise the old expectation comes back. The \`$CHECK_CHANGE_LABEL\` label stays while a commit changes an existing check's expectations, and a new commit that still does gets this comment again."
  gh api "repos/$REPO/issues/$pr/comments" -f body="$body" >/dev/null \
    && echo "said so on the pull request" \
    || echo "::warning::could not comment on #$pr"
}

# A fix of an open test-blocker issue that fails only in another language's
# Archicad (AC26 GER) is tested only there, so no INT pass ever comes for it:
# a trusted tester's pass in an Archicad (version and language) the issue
# names counts instead (the maintainer's decision, 28 Dec 2026). Prints
# {issue, passed: [contexts], first} for such a head, nothing for any other.
#   - The issue's title and its body's first line of text are read together,
#     as a long title is cut ("... Archicad 30 GER, Archicad 30" of an issue
#     that fails in INT too). An issue that names INT, or a version whose
#     language neither says, still needs an INT pass.
#   - Only a PASS counts. "FAIL ... informative only" is a success too, but
#     main fails there by definition, so it cannot tell whether the fix works;
#     one in an Archicad the issue names keeps the pull request for a person.
language_pass () {
  local head_name=$1 contexts=$2 issue
  [[ "$head_name" =~ ^claude/issue-([0-9]+)- ]] || return 0
  issue=${BASH_REMATCH[1]}
  jq -e 'any(.[]; .__typename == "StatusContext" and (.context | test("^archicad-test/AC[0-9]{2}-[A-Z]+$")) and .state == "SUCCESS"
                  and ((.description // "") | startswith("PASS ") and endswith(", trusted tester")))' <<<"$contexts" >/dev/null || return 0
  gh api "repos/$REPO/issues/$issue" 2>/dev/null | jq -c --argjson contexts "$contexts" '
    select(.state == "open" and .pull_request == null and ([.labels[].name] | index("test-blocker")))
    | .number as $issue
    | [(.title // ""), ((.body // "") | split("\n") | map(select(test("\\S") and (test("^\\s*<!--") | not))) | .[0] // "")]
    | [.[] | scan("\\b(?i:AC|Archicad[ \\t]?)([0-9]{2})\\b(?:[ \\t]([A-Z]{3})\\b)?") | {version: .[0], language: .[1]}]
    | [.[] | select(.language != null)] as $named
    | select(($named | length) > 0 and all($named[]; .language != "INT")
             and ((map(.version) - ($named | map(.version))) | length) == 0)
    | [$named[] | "archicad-test/AC\(.version)-\(.language)"] as $where
    | [$contexts[] | select(.__typename == "StatusContext" and (.context as $c | $where | index($c)))] as $results
    | select(all($results[]; (.description // "") | startswith("PASS ")))
    | [$results[] | select(.state == "SUCCESS" and ((.description // "") | endswith(", trusted tester")))]
    | select(length > 0)
    | {issue: $issue, passed: map(.context), first: (map(.createdAt // empty) | min // "")}' || true
}

echo "$(jq length <<<"$prs") open pull requests read in $(jq length <<<"$pages") quer$( [ "$(jq length <<<"$pages")" = 1 ] && echo y || echo ies), costing $(jq '[.[].data.rateLimit.cost] | add' <<<"$pages") GraphQL points ($(jq '.[-1].data.rateLimit.remaining' <<<"$pages") left this hour)."

if [ -n "${PR_LIST:-}" ]; then
  jq '[.[] | {number, title, author: (.author.login // ""), branch: .headRefName}]' <<<"$prs" > "$PR_LIST"
fi

if [ "$(jq length <<<"$prs")" -eq 0 ]; then
  echo "No open pull requests to consider."
  exit 0
fi

for pr in $(jq -r '.[].number' <<<"$prs"); do
  echo "::group::PR #$pr"
  releaseFix=false
  passedTests=""
  firstPass=""
  placedPass=0
  waitingTesters=""
  pj=$(jq -c --argjson n "$pr" 'first(.[] | select(.number == $n))' <<<"$prs")
  case "$EXCLUDE" in
    *" $pr "*) echo "skip: left out by the person who started the run"; echo "::endgroup::"; continue ;;
  esac

  draft=$(jq -r '.isDraft' <<<"$pj")
  mergeable=$(jq -r '.mergeable' <<<"$pj")
  base=$(jq -r '.baseRefName' <<<"$pj")
  author=$(jq -r '.author.login // ""' <<<"$pj")
  isBot=$(jq -r '.author.__typename == "Bot"' <<<"$pj")
  headOid=$(jq -r '.headRefOid' <<<"$pj")
  headName=$(jq -r '.headRefName' <<<"$pj")
  fromFork=$(jq -r '.isCrossRepository' <<<"$pj")
  body=$(jq -r '.body // ""' <<<"$pj")
  # A person's pull request labelled needs-test or needs-try (a person with
  # write access set it: the runners test it, see below) is merged like the
  # issue bot's: once a trusted tester tried its head, whoever wrote it.
  labelTest=$(jq -r '[.labels.nodes[].name] | index("needs-test") != null' <<<"$pj")
  labelTry=$(jq -r '[.labels.nodes[].name] | index("needs-try") != null' <<<"$pj")
  personTested=false
  if [ "$isBot" != "true" ] && { [ "$labelTest" = "true" ] || [ "$labelTry" = "true" ]; }; then
    personTested=true
  fi

  if [ "$draft" != "false" ]; then
    echo "skip: not an open, ready pull request (draft=$draft)"
    echo "::endgroup::"; continue
  fi

  if [ "$base" != "main" ]; then
    echo "skip: targets '$base', not main - stacked pull requests are merged by hand"
    echo "::endgroup::"; continue
  fi

  # A person holds any pull request - the bot's or a person's - with
  # `do-not-merge` or `needs-maintainer` (or by making it a draft).
  if jq -e '[.labels.nodes[].name] | (index("do-not-merge") or index("needs-maintainer"))' <<<"$pj" >/dev/null; then
    echo "skip: labelled do-not-merge or needs-maintainer"
    echo "::endgroup::"; continue
  fi

  # The check runs and statuses of the head commit, in one list:
  # {__typename: CheckRun, name, status, conclusion, startedAt,
  # checkSuite.workflowRun.workflow.name} and {__typename:
  # StatusContext, context, state, createdAt}.
  if [ "$(jq -r '.commits.nodes[0].commit.oid // ""' <<<"$pj")" != "$headOid" ]; then
    echo "skip: could not read the checks of the head commit $headOid"
    echo "::endgroup::"; continue
  fi
  statuses=$(jq -c '[.commits.nodes[0].commit.status.contexts[]? | {__typename: "StatusContext", context, state, description, createdAt}]' <<<"$pj")
  if jq -e '.commits.nodes[0].commit.checkSuites | .totalCount > 10 or any(.nodes[]; .checkRuns.totalCount > 50)' <<<"$pj" >/dev/null; then
    # More than the query reads: the head's check runs over REST.
    if ! runs=$(gh api --paginate "repos/$REPO/commits/$headOid/check-runs?per_page=100&filter=all" \
         --jq '.check_runs[] | {__typename: "CheckRun", name, status: (.status | ascii_upcase),
                conclusion: ((.conclusion // "") | ascii_upcase | if . == "" then null else . end),
                startedAt: .started_at, checkSuite: {workflowRun: {workflow: {name: ""}}}}' | jq -c -s '.'); then
      echo "skip: could not read the check runs of $headOid"
      echo "::endgroup::"; continue
    fi
  else
    runs=$(jq -c '[.commits.nodes[0].commit.checkSuites.nodes[] | (.workflowRun.workflow.name // "") as $wf
                   | .checkRuns.nodes[] | {__typename: "CheckRun", name, status, conclusion, startedAt,
                                           checkSuite: {workflowRun: {workflow: {name: $wf}}}}]' <<<"$pj")
  fi
  contexts=$(jq -c -n --argjson a "$runs" --argjson b "$statuses" '$a + $b')
  # The international Archicad decides (CLAUDE.md, "Checks: never weaken to
  # pass"): a failure in another language's Archicad ("FAIL 3/5 GER, tested
  # by ...") is a language or template issue. It is shown here and left to
  # the review, and neither blocks the merge nor counts; an older failure
  # that names no language still blocks.
  otherLanguage='(.__typename == "StatusContext" and (.context | startswith("archicad-test/"))
                  and (.state == "FAILURE" or .state == "ERROR")
                  and ((.description // "") | test("^FAIL [0-9]+/[0-9]+ [A-Z]{2,8}, ") and (test("^FAIL [0-9]+/[0-9]+ INT, ") | not)))'
  informative=$(jq -r "[.[] | select($otherLanguage) | .context + \" (\" + .description + \")\"] | join(\"; \")" <<<"$contexts")
  if [ -n "$informative" ]; then
    echo "informative only, failed in another language's Archicad than INT: $informative"
    contexts=$(jq -c "[.[] | select($otherLanguage | not)]" <<<"$contexts")
  fi

  # Gate 1: the author must have write access - or it is the issue
  # bot's own pull request and clears the bot gates (see the header).
  # No other bot qualifies.
  if [ "$isBot" = "true" ]; then
    case "$author" in
      app/github-actions|github-actions\[bot\]|github-actions) ;;
      *)
        echo "skip: opened by a bot other than the issue bot ($author)"
        echo "::endgroup::"; continue
        ;;
    esac
    if [ "${BOT_AUTO_MERGE:-}" = "false" ]; then
      echo "skip: bot pull requests are not merged (BOT_AUTO_MERGE is false)"
      echo "::endgroup::"; continue
    fi
    case "$headName" in
      claude/*) ;;
      *) echo "skip: the bot's branch '$headName' is not under claude/"; echo "::endgroup::"; continue ;;
    esac
    if [ "$fromFork" != "false" ]; then
      echo "skip: a bot pull request from another repository"
      echo "::endgroup::"; continue
    fi
  fi

  # The issue bot's pull requests, and a person's labelled needs-test or
  # needs-try: the gates of a tested change.
  if [ "$isBot" = "true" ] || [ "$personTested" = "true" ]; then
    # The builds ran on this head commit (checks of a dispatch run
    # attach to the commit, so gate 2 alone would pass a pull request
    # whose builds were never started).
    names=$(jq -r '.[] | select(.__typename == "CheckRun") | .name' <<<"$contexts")
    missing=""
    for want in generate_docs build_win build_mac build_installer; do
      printf '%s\n' "$names" | grep -q "^$want" || missing="$missing $want"
    done
    printf '%s\n' "$names" | grep -qx "build" || missing="$missing build(grasshopper)"
    if [ -n "$missing" ]; then
      echo "skip: build checks missing on $headOid:$missing"
      echo "::endgroup::"; continue
    fi

    # The review: claude-review must be a success (the newest status of
    # that context on the head, which is what the query reads).
    latest=$(jq -r 'first(.[] | select(.__typename == "StatusContext" and .context == "claude-review") | .state) // ""' <<<"$contexts" | tr '[:upper:]' '[:lower:]')
    if [ "$latest" != "success" ]; then
      echo "skip: claude-review is '${latest:-not set}' on $headOid"
      echo "::endgroup::"; continue
    fi

    # Archicad tests: the newest status of each archicad-test/*
    # context (set by archicad_test_status.yml from a community test
    # result) must not be a failure, so a later PASS on the same head
    # unblocks it. No status means nobody tested it: no block.
    failedTests=$(jq -r '[.[] | select(.__typename == "StatusContext" and (.context | startswith("archicad-test/"))
                         and (.state == "FAILURE" or .state == "ERROR")) | .context] | join(" ")' <<<"$contexts")
    if [ -n "$failedTests" ]; then
      echo "skip: the Archicad test failed on $headOid: $failedTests"
      echo "::endgroup::"; continue
    fi
    # A trusted tester's community test passed on this head in the
    # international (INT) Archicad (and none failed, above): it has been
    # tried in Archicad, which is what a bot pull request waits for
    # (below). Only archicad_test_status.yml writes that description
    # ("PASS 5/5 INT, tested by ..., trusted tester"; see its header);
    # anyone else's pass counts for nothing, as anyone can post one, and
    # a pass in another language's Archicad, or one that names no
    # language, counts for nothing either - except for a fix of a
    # test-blocker that fails only in that language (language_pass, below).
    intPass='.__typename == "StatusContext" and (.context | startswith("archicad-test/")) and .state == "SUCCESS"
             and ((.description // "") | test("^PASS [0-9]+/[0-9]+ INT, ") and endswith(", trusted tester"))'
    passedTests=$(jq -r "[.[] | select($intPass) | .context] | join(\" \")" <<<"$contexts")
    # When the first of those passes was recorded: a tester's runner posts
    # one result per Archicad version, one after the other, so the merge
    # waits BOT_TEST_SETTLE_MINUTES after it for the others (below).
    firstPass=$(jq -r "[.[] | select($intPass) | .createdAt // empty] | min // \"\"" <<<"$contexts")
    # Where each trusted pass stands in its tester's pass: the runner ends its
    # result with "(2 of 5 versions)", which archicad_test_status.yml writes
    # as "tested by <login>, version 2 of 5" into the description. A tester
    # whose runner said where it stands but has not posted its last version
    # is still testing the others (each version of a combined build takes
    # about 40 minutes), so the merge waits for that tester's last version.
    placed=$(jq -c '[.[] | select(.__typename == "StatusContext" and (.context | startswith("archicad-test/"))
                    and .state == "SUCCESS") | (.description // "") | select(test("^PASS [0-9]+/[0-9]+ INT, "))
                    | capture("tested by (?<who>[^,]+), version (?<k>[0-9]+) of (?<m>[0-9]+), trusted tester$")]' <<<"$contexts")
    placedPass=$(jq -r 'length' <<<"$placed")
    waitingTesters=$(jq -r 'group_by(.who) | map(select(all(.[]; .k != .m)) | .[0].who
                            + " (" + (map(.k) | sort | join(", ")) + " of " + .[0].m + ")") | join(", ")' <<<"$placed")
  fi

  # Gate 2: every check has to have passed. Pending, failing or
  # cancelled all stop the merge; skipped checks are fine, and a pull
  # request with no checks at all is not merged either.
  # The latest run of each check counts: a build started again
  # replaces the run it superseded (cancelled) on the same commit.
  # API Coverage is left out: it no longer runs on pull requests, but
  # heads pushed before that still carry its check, which never
  # tested the pull request's code and was cancelled more often than
  # not. The buckets are those of `gh pr checks`, which this replaced.
  checks=$(jq '[.[] | if .__typename == "CheckRun"
                       then {name, workflow: (.checkSuite.workflowRun.workflow.name // ""), startedAt: (.startedAt // ""),
                             state: (if .status == "COMPLETED" then .conclusion else .status end)}
                       else {name: .context, workflow: "", startedAt: (.createdAt // ""), state} end
               | .bucket = (if .state == "SUCCESS" then "pass"
                            elif .state == "SKIPPED" or .state == "NEUTRAL" then "skipping"
                            elif .state == "CANCELLED" then "cancel"
                            elif .state == "ERROR" or .state == "FAILURE" or .state == "TIMED_OUT" or .state == "ACTION_REQUIRED" then "fail"
                            else "pending" end)
               | select(.workflow != "API Coverage")]
               | group_by([.workflow, .name]) | map(max_by(.startedAt))' <<<"$contexts")
  total=$(jq 'length' <<<"$checks")
  if [ "$total" -eq 0 ]; then
    echo "skip: no checks have reported yet"
    echo "::endgroup::"; continue
  fi
  notPassing=$(jq -r '[.[] | select(.bucket != "pass" and .bucket != "skipping")] | length' <<<"$checks")
  if [ "$notPassing" -ne 0 ]; then
    echo "skip: $notPassing of $total checks are not green:"
    jq -r '.[] | select(.bucket != "pass" and .bucket != "skipping") | "    \(.bucket)  \(.name)"' <<<"$checks"
    echo "::endgroup::"; continue
  fi

  # From here on each gate costs a call, so only pull requests that
  # passed everything above get this far.
  if [ "$isBot" = "true" ] || [ "$personTested" = "true" ]; then
    # Only tested changes go out: a bot pull request is merged once a
    # trusted tester tried its head in Archicad, never because time
    # passed - except a change to the website and docs alone, which
    # nothing runs in Archicad. A person's pull request gets here only
    # labelled needs-test or needs-try, and its labels alone say what it
    # needs (the runners test only what is labelled): a trusted tester's
    # pass for needs-test, a try that works for needs-try. What a bot
    # pull request needs:
    #   - a release fix (see the header): nothing more. Its build failed
    #     the release, the green build is its test, and the release
    #     waits on it;
    #   - the PR Smasher, started by hand by a person with write access
    #     (only they can start a workflow): nothing more either, their
    #     decision to ship what is ready, tested or not. Every other gate
    #     still applies - the labels, drafts, builds, a passing review,
    #     no failed Archicad test or problem found by hand, no open
    #     thread or change request by a person, and the release critical
    #     paths;
    #   - a change to the add-on's code (archicad-addon/Sources/) or to a
    #     check in archicad-addon/Test/checks/: a trusted tester's
    #     community test of the head passed. The steward labels both
    #     needs-test; the runners run the pull request's own checks and
    #     those of the commands its change reaches (every check on a new
    #     Archicad version, or when no check reaches the change); a fix
    #     of an open test-blocker issue on its first trusted pass (in the
    #     language it fails in, when it never fails in INT: language_pass),
    #     the others once the tester's last version is in;
    #   - one labelled needs-try (a dialog, the palette, a menu, which no
    #     check reaches; the steward labels a change to builtin-scripts/
    #     and a pull request with a "## Try it in Archicad" section): a
    #     trusted tester tried its head by hand and found it works (a
    #     `tapir-try: ... WORKS` comment), and nobody found a problem with
    #     that head. A pull request can need both;
    #   - a change to the website and docs alone (docs/, branding/,
    #     Markdown, archicad-addon/Examples/): its review has passed for
    #     BOT_DELAY_HOURS (default 72), the time people get to look.
    # Anything else - a Grasshopper component, a marketplace script (no
    # add-on is built for it, so the runner has nothing to try it with) -
    # no tester can run, so a person merges it.
    if ! testedFiles=$(gh pr diff "$pr" --repo "$REPO" --name-only); then
      echo "skip: could not read the diff"
      echo "::endgroup::"; continue
    fi
    # A bot pull request that changes the expectations of an existing check
    # needs a person, whatever else it passed (the PR Smasher and a release
    # fix too): a check made to pass proves nothing (CLAUDE.md, "Checks:
    # never weaken to pass").
    if [ "$isBot" = "true" ] && grep -qE '^archicad-addon/Test/checks/[^/]+\.json$' <<<"$testedFiles"; then
      if ! changedChecks=$(changed_check_expectations "$pr" "$headOid"); then
        echo "skip: could not compare its check files with main's - a person merges it"
        echo "::endgroup::"; continue
      fi
      if [ -n "$changedChecks" ]; then
        echo "skip: it changes the expectations of an existing check - a person merges it:"
        printf '%s\n' "$changedChecks" | head -n 5 | sed 's/^/    /'
        flag_check_change "$pr" "$headOid" "$changedChecks" "$pj"
        echo "::endgroup::"; continue
      fi
    fi
    # The label stays only while a head changes an existing check's
    # expectations: a later head that no longer does loses it.
    if [ "$isBot" = "true" ] && [ "${DRY_RUN:-}" != "true" ] \
       && jq -e --arg l "$CHECK_CHANGE_LABEL" '[.labels.nodes[].name] | index($l) != null' <<<"$pj" >/dev/null; then
      gh api -X DELETE "repos/$REPO/issues/$pr/labels/$CHECK_CHANGE_LABEL" >/dev/null \
        && echo "removed the $CHECK_CHANGE_LABEL label: this head changes no existing check's expectations" \
        || echo "::warning::could not remove the $CHECK_CHANGE_LABEL label from #$pr"
    fi
    hasCheck=false changesAddOn=false docsOnly=true needsTry=false
    if grep -qE '^archicad-addon/Test/checks/[^/]+\.json$' <<<"$testedFiles"; then
      hasCheck=true
    fi
    if grep -qE '^archicad-addon/Sources/' <<<"$testedFiles"; then
      changesAddOn=true
    fi
    if grep -qvE '^docs/|^branding/|\.md$|^archicad-addon/Examples/' <<<"$testedFiles"; then
      docsOnly=false
    fi
    if jq -e '[.labels.nodes[].name] | index("needs-try")' <<<"$pj" >/dev/null \
       || grep -qE '^builtin-scripts/' <<<"$testedFiles"; then
      needsTry=true
    fi
    if [ "$personTested" = "true" ]; then
      # Its labels say which test it needs; a change to builtin-scripts/,
      # which no check runs, still needs a try by hand, as for the bot.
      hasCheck=$labelTest changesAddOn=false
      [ "$labelTry" = "true" ] && needsTry=true
    fi
    if [ "$isBot" = "true" ] && [ "${RELEASE_FIX:-}" != "false" ]; then
      fixes=$(printf '%s\n' "$body" \
        | grep -oE '(Fixes|Closes|Resolves) #[0-9]+' | head -n 1 | grep -oE '[0-9]+' || true)
      case "$headName" in
        "claude/issue-$fixes-"*)
          # The marker alone proves nothing: the Discord issue bot also
          # opens issues as the Actions bot with anyone's text in them,
          # and the issue bot can set labels and edit bodies. So the
          # marker must open the body and name a weekly release run
          # that really failed, the issue must have been opened while
          # that run was going, and its version must be the one main
          # still carries (the release that is waiting).
          issueJson=""
          if [ -n "$fixes" ]; then
            issueJson=$(gh issue view "$fixes" --repo "$REPO" --json state,author,labels,body,createdAt \
              --jq 'select(.state == "OPEN"
                     and (.author.login == "app/github-actions" or .author.login == "github-actions[bot]" or .author.login == "github-actions")
                     and ([.labels[].name] | index("release-failure"))
                     and ([.labels[].name] | index("needs-maintainer") | not))' 2>/dev/null || true)
          fi
          [ -n "$issueJson" ] || issueJson='{}'
          marker=$(jq -r '.body // ""' <<<"$issueJson" | head -n 1 \
            | grep -oE '^<!-- release-failure: [0-9]+\.[0-9]+\.[0-9]+ run=[0-9]+ -->$' || true)
          if [ -n "$marker" ]; then
            markVersion=$(awk '{print $3}' <<<"$marker")
            markRun=$(awk '{print $4}' <<<"$marker"); markRun=${markRun#run=}
            created=$(jq -r '.createdAt' <<<"$issueJson")
            mainVersion=$(gh api -H 'Accept: application/vnd.github.raw' \
              "repos/$REPO/contents/tools/package_info.json?ref=main" 2>/dev/null | jq -r '.version' 2>/dev/null || true)
            if [ "$mainVersion" = "$markVersion" ] && gh api "repos/$REPO/actions/runs/$markRun" \
                 --jq "select(.path == \".github/workflows/weekly_release.yml\" and .conclusion == \"failure\"
                        and .run_started_at <= \"$created\" and .updated_at >= \"$created\") | .id" 2>/dev/null | grep -q .; then
              releaseFix=true
              echo "release fix for #$fixes ($markVersion, release run $markRun): needs no test in Archicad"
            else
              echo "#$fixes carries a release-failure marker that does not match a failed release of $mainVersion - it needs a test like any other"
            fi
          fi
          ;;
      esac
    fi

    # The tries by hand posted on a needs-try pull request (the runner's
    # `try`): the first line of each says what was found and for which
    # commit. A try sets no commit status, so they are read from the
    # comments. Anyone's problem with this head stops it, as a failed
    # Archicad test does (the PR Smasher too); only a trusted tester's
    # "works" counts as tried (see archicad_test_status.yml for who).
    worksBy="" problemBy=""
    if [ "$needsTry" = "true" ]; then
      if ! tries=$(gh api --paginate "repos/$REPO/issues/$pr/comments?per_page=100" \
           --jq '.[] | select(.user.type != "Bot") | {login: .user.login, association: .author_association,
                  line: (.body | split("\n")[0] | rtrimstr("\r"))} | select(.line | startswith("tapir-try: "))' \
           | jq -c -s '.'); then
        echo "skip: could not read the comments"
        echo "::endgroup::"; continue
      fi
      testers=${TRUSTED_TESTERS:-}
      re='^tapir-try: AC[0-9]{2} ([A-Za-z_-]{2,8} )?(WORKS|PROBLEM) build ([0-9a-f]{7,40})( |$)'
      while IFS=$'\t' read -r login association line; do
        [[ "$line" =~ $re ]] || continue
        language=${BASH_REMATCH[1]% }; verdict=${BASH_REMATCH[2]}; sha=${BASH_REMATCH[3]}
        case "$headOid" in "$sha"*) ;; *) continue ;; esac
        if [ "$verdict" = "PROBLEM" ]; then problemBy+=" $login"; continue; fi
        # Only a try in the international Archicad works for the merge.
        [ "${language^^}" = "INT" ] || continue
        trusted=false
        case "$association" in OWNER|MEMBER|COLLABORATOR) trusted=true ;; esac
        for tester in ${testers//,/ }; do
          if [ "${tester,,}" = "${login,,}" ]; then trusted=true; fi
        done
        if [ "$trusted" = "true" ]; then worksBy+=" $login"; fi
      done < <(jq -r '.[] | [.login, .association, .line] | @tsv' <<<"$tries")
      if [ -n "$problemBy" ]; then
        echo "skip: a try by hand found a problem with $headOid (by$problemBy)"
        echo "::endgroup::"; continue
      fi
    fi

    tested=""
    if [ "$releaseFix" = "true" ]; then
      tested="release fix"
    elif [ "$isBot" = "true" ] && [ "${PR_SMASHER:-}" = "true" ]; then
      tested="the PR Smasher, started by a person"
      echo "the PR Smasher: merged without a test in Archicad if it is otherwise ready"
    elif [ "$hasCheck" = "true" ] || [ "$changesAddOn" = "true" ] || [ "$needsTry" = "true" ]; then
      blockerFix=""
      if { [ "$hasCheck" = "true" ] || [ "$changesAddOn" = "true" ]; } && [ -z "$passedTests" ]; then
        languagePass=$(language_pass "$headName" "$contexts")
        if [ -n "$languagePass" ]; then
          blockerFix=$(jq -r '.issue' <<<"$languagePass")
          passedTests=$(jq -r '.passed | join(" ")' <<<"$languagePass")
          firstPass=$(jq -r '.first' <<<"$languagePass")
          echo "test-blocker issue #$blockerFix fails only in another language's Archicad than INT: a trusted pass there counts ($passedTests)"
        fi
      fi
      if { [ "$hasCheck" = "true" ] || [ "$changesAddOn" = "true" ]; } && [ -z "$passedTests" ]; then
        if [ "$personTested" = "true" ]; then
          echo "skip: waiting for a trusted tester's community test of $headOid (labelled needs-test)"
        else
          echo "skip: waiting for a trusted tester's community test of $headOid (it changes the add-on or a check)"
        fi
        echo "::endgroup::"; continue
      fi
      # The first version's pass is not the tester's last word: the runner
      # tests its other Archicad versions next, and a failure there blocks
      # (gate 1). #3783 merged on AC27's pass while AC25 and AC26 were still
      # being tested. A runner that says where each result stands in its pass
      # ("version 2 of 5") is waited for until it posted its last version (at
      # most BOT_TEST_LAST_VERSION_HOURS, default 6, after the first trusted
      # pass, for a runner that stopped partway); archicad_test_status.yml
      # starts this workflow after that last version. A runner that does not
      # say it gets BOT_TEST_SETTLE_MINUTES (default 10) after the first
      # trusted pass, and archicad_test_status.yml starts this workflow then.
      # A fix of an open test-blocker issue (the issue named by its claude/issue-<n>-
      # branch carries the label) is merged on its first trusted pass on a version
      # the issue fails on, without waiting for the tester's other versions: what
      # fails on main holds every other pull request's test, and the runner tests
      # such a fix only on those versions (target_versions in the runner). The
      # versions are read as the runner reads them (failing_versions): those the
      # title names, else those of the body's first line of text; an issue that
      # names none takes a pass on any version.
      if [ -z "$blockerFix" ] && [ -n "$passedTests" ] && [[ "$headName" =~ ^claude/issue-([0-9]+)- ]]; then
        blocker=${BASH_REMATCH[1]}
        failsIn=$(gh api "repos/$REPO/issues/$blocker" --jq 'select(.state == "open" and .pull_request == null and ([.labels[].name] | index("test-blocker")))
                   | [(.title // "") | scan("(?i)\\b(?:AC|Archicad[ \\t]?)([0-9]{2})\\b") | .[0]] as $title
                   | (if ($title | length) > 0 then $title
                      else [(.body // "") | split("\n") | map(select(test("\\S") and (test("^\\s*<!--") | not)))
                            | (.[0] // "") | scan("(?i)\\b(?:AC|Archicad[ \\t]?)([0-9]{2})\\b") | .[0]] end)
                   | "versions:" + (unique | join(" "))' 2>/dev/null || true)
        case "$failsIn" in
          versions:*)
            failsIn=${failsIn#versions:}
            if [ -z "$failsIn" ]; then
              blockerFix=$blocker
            else
              for v in $failsIn; do
                if grep -qw "archicad-test/AC$v" <<<"$passedTests"; then blockerFix=$blocker; fi
              done
              if [ -z "$blockerFix" ]; then
                echo "it fixes the open test-blocker issue #$blocker, which fails in AC${failsIn// /, AC}: no trusted pass there yet, so it waits as the others do"
              fi
            fi
            ;;
        esac
      fi
      if [ -n "$passedTests" ] && [ -n "$firstPass" ] && [ -n "$blockerFix" ]; then
        echo "it fixes the open test-blocker issue #$blockerFix: merged on its first trusted pass where it fails, without waiting for the tester's other versions"
      elif [ -n "$passedTests" ] && [ -n "$firstPass" ]; then
        if [ -n "$waitingTesters" ]; then
          cap=${BOT_TEST_LAST_VERSION_HOURS:-6}
          case "$cap" in ''|*[!0-9]*) cap=6 ;; esac
          wait=$(( cap * 3600 ))
          why="until the last Archicad version of $waitingTesters is in"
        elif [ "$(wc -w <<<"$passedTests")" -gt "${placedPass:-0}" ]; then
          # a trusted pass without a place: an older runner's, whose other
          # versions may still come
          settle=${BOT_TEST_SETTLE_MINUTES:-10}
          case "$settle" in ''|*[!0-9]*) settle=10 ;; esac
          wait=$(( settle * 60 ))
          why="for the tester's other Archicad versions"
        else
          wait=0   # every trusted pass says where it stands, and each tester's last version is in
        fi
        passAge=$(( $(date -u +%s) - $(date -u -d "$firstPass" +%s) ))
        if [ "$passAge" -lt "$wait" ]; then
          until=$(date -u -d "@$(( $(date -u -d "$firstPass" +%s) + wait ))" +"%d %b %H:%M")
          echo "skip: a trusted tester passed it ($passedTests); waiting $why (at most until $until UTC)"
          echo "::endgroup::"; continue
        fi
      fi
      if [ "$needsTry" = "true" ] && [ -z "$worksBy" ]; then
        echo "skip: waiting for a trusted tester to try $headOid by hand (needs-try, or it changes builtin-scripts/)"
        echo "::endgroup::"; continue
      fi
      [ -z "$passedTests" ] || tested="a trusted tester passed its checks ($passedTests)${blockerFix:+, fixes test-blocker #$blockerFix}"
      if [ -n "$worksBy" ]; then
        tested="${tested:+$tested; }a trusted tester tried it by hand (by$worksBy)"
      fi
    elif [ "$docsOnly" = "true" ]; then
      # Nothing here runs in Archicad: its review must have passed at
      # least delayHours ago (the start of the newest run of successes;
      # statuses come newest first), the time people get to look.
      delayHours=${BOT_DELAY_HOURS:-72}
      case "$delayHours" in ''|*[!0-9]*) delayHours=72 ;; esac
      if ! reviews=$(gh api "repos/$REPO/commits/$headOid/statuses?per_page=100" \
           --jq '[.[] | select(.context == "claude-review") | {state, created_at}]'); then
        echo "skip: could not read the commit statuses"
        echo "::endgroup::"; continue
      fi
      since=$(jq -r 'reduce .[] as $s ({stop: false, t: null};
                       if .stop then . elif $s.state == "success" then .t = $s.created_at else .stop = true end) | .t' <<<"$reviews")
      if [ "$since" = "null" ] || [ -z "$since" ]; then
        echo "skip: claude-review is not a success on $headOid"
        echo "::endgroup::"; continue
      fi
      age=$(( $(date -u +%s) - $(date -u -d "$since" +%s) ))
      if [ "$age" -lt $(( delayHours * 3600 )) ]; then
        echo "skip: it changes only the website and docs; the review passed $((age / 3600))h ago, waiting until ${delayHours}h"
        echo "::endgroup::"; continue
      fi
      tested="only the website and docs, review passed $((age / 3600))h ago"
    else
      echo "skip: nothing a tester can run (a Grasshopper component, a marketplace script, ...) - a person merges it"
      echo "::endgroup::"; continue
    fi

    # People: no unresolved thread a person opened, and no reviewer
    # whose latest review requests changes.
    if ! people=$(gh api graphql -F owner="${REPO%/*}" -F name="${REPO#*/}" -F number="$pr" -f query='
        query($owner: String!, $name: String!, $number: Int!) {
          repository(owner: $owner, name: $name) {
            pullRequest(number: $number) {
              reviewThreads(first: 100) { nodes { isResolved comments(first: 1) { nodes { author { login } } } } }
              reviews(last: 100) { nodes { state author { login } } }
            }
          }
        }' --jq '.data.repository.pullRequest'); then
      echo "skip: could not read the reviews"
      echo "::endgroup::"; continue
    fi
    openByPeople=$(jq '[.reviewThreads.nodes[] | select((.isResolved | not) and (.comments.nodes[0].author.login != "github-actions"))] | length' <<<"$people")
    # As on GitHub: a reviewer's request stands until their approval
    # or its dismissal - a later COMMENTED review does not clear it.
    changesRequested=$(jq '[.reviews.nodes[] | select(.state != "COMMENTED" and .state != "PENDING")]
                           | group_by(.author.login) | map(last | select(.state == "CHANGES_REQUESTED")) | length' <<<"$people")
    if [ "$openByPeople" -ne 0 ] || [ "$changesRequested" -ne 0 ]; then
      echo "skip: $openByPeople unresolved thread(s) by people, $changesRequested change request(s)"
      echo "::endgroup::"; continue
    fi
    if [ "$isBot" = "true" ]; then
      permission="issue bot, tested: $tested"
    else
      # The runners install a labelled pull request's build on testers'
      # machines, so the label must come from a person with write access
      # (or the author has it). Their later pushes are tested and merged
      # the same way without a person looking again: the maintainers'
      # decision.
      permission=$(gh api "repos/$REPO/collaborators/$author/permission" \
        --jq '.permission' 2>/dev/null || echo "none")
      case "$permission" in
        admin|write|maintain) permission="person ($permission), tested: $tested" ;;
        *)
          labeller=$(gh api --paginate "repos/$REPO/issues/$pr/events?per_page=100" \
            --jq '.[] | select(.event == "labeled" and (.label.name == "needs-test" or .label.name == "needs-try")) | .actor.login' \
            2>/dev/null | tail -n 1 || true)
          byWho=none
          if [ -n "$labeller" ]; then
            byWho=$(gh api "repos/$REPO/collaborators/$labeller/permission" --jq '.permission' 2>/dev/null || echo "none")
          fi
          case "$byWho" in
            admin|write|maintain) permission="person, labelled by $labeller, tested: $tested" ;;
            *)
              echo "skip: author $author has '$permission' access and the test label was not set by a person with write access (${labeller:-nobody found})"
              echo "::endgroup::"; continue
              ;;
          esac
          ;;
      esac
    fi
  else
    permission=$(gh api "repos/$REPO/collaborators/$author/permission" \
      --jq '.permission' 2>/dev/null || echo "none")
    case "$permission" in
      admin|write|maintain) ;;
      *)
        echo "skip: author $author has '$permission' access, not write"
        echo "::endgroup::"; continue
        ;;
    esac
  fi

  # Gate 3: the diff must not touch the release critical paths.
  if ! files=$(gh pr diff "$pr" --repo "$REPO" --name-only); then
    echo "skip: could not read the diff"
    echo "::endgroup::"; continue
  fi
  protectedFiles=$(printf '%s\n' "$files" | grep -E "$PROTECTED" || true)
  if [ "$protectedFiles" = "archicad-addon/devkits.json" ] && [ "$isBot" = "true" ]; then
    if devkits_appended "$headOid" "$headName"; then
      echo "devkits.json only gains new Archicad versions, on the DevKit update's branch - allowed"
      protectedFiles=""
    else
      echo "devkits.json changes more than appending new Archicad versions on a claude/devkit-<version>-<release> branch"
    fi
  fi
  if [ -n "$protectedFiles" ]; then
    echo "skip: touches a release critical path:"
    printf '%s\n' "$protectedFiles" | sed 's/^/    /'
    echo "::endgroup::"; continue
  fi

  # Conflicts, or a base branch that has moved on. GitHub computes
  # mergeability in the background and resets it whenever main moves,
  # so the first read after a merge is often UNKNOWN: ask again.
  for attempt in 1 2 3; do
    [ "$mergeable" = "UNKNOWN" ] || break
    sleep 5
    mergeable=$(gh pr view "$pr" --repo "$REPO" --json mergeable --jq '.mergeable' 2>/dev/null || echo UNKNOWN)
  done
  if [ "$mergeable" != "MERGEABLE" ]; then
    echo "skip: not mergeable (mergeable=$mergeable)"
    echo "::endgroup::"; continue
  fi

  if [ "${DRY_RUN:-}" = "true" ]; then
    echo "would merge: all three gates passed ($total checks green, author $author: $permission)"
    echo "::endgroup::"; continue
  fi
  echo "merging: all three gates passed ($total checks green, author $author: $permission)"

  # --match-head-commit pins the merge to the commit the gates were
  # evaluated against. Without it a push landing between the checks
  # above and this call would merge code no gate ever saw - including
  # one adding files under .github/, which is what gate 3 exists to
  # stop. A moved head fails here and is re-evaluated next run.
  #
  # The merge is also allowed to fail without aborting the sweep:
  # branch protection, disabled merge commits or a stale pull request
  # must not leave every later candidate unevaluated.
  if ! gh pr merge "$pr" --repo "$REPO" --merge \
       --match-head-commit "$headOid"; then
    echo "skip: the merge was refused - the head moved, branch protection, or merge commits are disabled"
    echo "::endgroup::"; continue
  fi
  echo "merged at $headOid"

  # The builds still queued or running on its branch: a merge made with this
  # token starts no workflow, so cancel_closed_pr_builds.yml does not see it (#4445).
  if [ "$fromFork" != "true" ]; then
    bash "$(dirname "${BASH_SOURCE[0]}")/cancel_pr_builds.sh" "$pr" \
      || echo "::warning::could not cancel the builds left on $headName"
  fi

  # Delete the merged head branch, as `gh pr merge --delete-branch`
  # did, but first move every open pull request stacked on it to
  # this pull request's base. Deleting a branch through the API
  # closes the pull requests based on it, and a closed pull request
  # can no longer be retargeted (#3597, #3598); GitHub only
  # retargets them itself for its own "Automatically delete head
  # branches" setting, which is off here. A fork's branch is not
  # ours to delete, and one that moved after the merge is kept.
  if [ "$fromFork" != "true" ]; then
    stacked=$(gh api "repos/$REPO/pulls?state=open&base=$headName&per_page=100" --jq '.[].number' || echo FAILED)
    retargeted=true
    for dependent in $stacked; do
      if [ "$dependent" = "FAILED" ] || ! gh api -X PATCH "repos/$REPO/pulls/$dependent" -f base="$base" >/dev/null; then
        retargeted=false
        echo "::warning::could not move #${dependent} from $headName to $base: keeping $headName"
      else
        echo "moved #$dependent from $headName to $base"
      fi
    done
    tip=$(gh api "repos/$REPO/git/ref/heads/$headName" --jq '.object.sha' 2>/dev/null || true)
    if [ "$retargeted" = "true" ] && [ "$tip" = "$headOid" ]; then
      gh api -X DELETE "repos/$REPO/git/refs/heads/$headName" >/dev/null \
        && echo "deleted $headName" \
        || echo "::warning::could not delete $headName"
    elif [ "$retargeted" = "true" ]; then
      echo "keep $headName: its tip moved after the merge"
    fi
  fi

  # A release fix: start the release again, which re-tags the
  # unpublished version on the fixed main. A merge made with this
  # token starts no run by itself.
  if [ "$releaseFix" = "true" ]; then
    gh workflow run weekly_release.yml --repo "$REPO" --ref main \
      && echo "started weekly_release.yml for the fixed main" \
      || echo "::warning::merged release fix #$pr, but could not start weekly_release.yml - start it by hand"
  fi

  # A part of a split issue, from before the issue bot stopped splitting
  # (claude_issue_triage.yml), says `Part k of N of #n` instead of `Fixes`,
  # so the issue stays open until every part is in: close it once all N
  # parts are merged.
  if [ "$isBot" = "true" ]; then
    part=$(printf '%s\n' "$body" \
      | grep -oE 'Part [0-9]+ of [0-9]+ of #[0-9]+' | head -n 1 || true)
    if [ -n "$part" ]; then
      parts=$(awk '{print $4}' <<<"$part"); issue=${part##*#}
      merged=$(gh pr list --repo "$REPO" --state merged --limit 500 --json headRefName,author \
        --jq "[.[] | select(.author.login == \"app/github-actions\" or .author.login == \"github-actions[bot]\" or .author.login == \"github-actions\")
               | .headRefName | capture(\"^claude/issue-${issue}-part(?<k>[0-9]+)-\") | .k] | unique | length" || echo 0)
      echo "split issue #$issue: $merged of $parts parts merged"
      if [ "$merged" -ge "$parts" ]; then
        gh issue close "$issue" --repo "$REPO" --reason completed \
          --comment "All $parts parts are merged; closing." || echo "::warning::could not close #$issue"
      fi
    fi
    # A field-coverage or api-coverage issue's pull request: its workflow closes the
    # issue and opens the next one, which a merge with this token would not start.
    # Each sorts out itself which merges are its own; their runs are cheap.
    case "$headName" in claude/issue-*)
      for workflow in field_coverage_issues.yml api_coverage_issues.yml; do
        gh workflow run "$workflow" --repo "$REPO" --ref main \
          || echo "::warning::could not start $workflow after #$pr"
      done ;;
    esac
  fi
  echo "::endgroup::"
done
