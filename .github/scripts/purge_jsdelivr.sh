#!/usr/bin/env bash
# Asks jsDelivr to fetch again the files of the commit just pushed to a data branch.
#
#     purge_jsdelivr.sh <branch>        (in a checkout of that branch, after the push)
#
# The website reads the data branches (site-data, api-coverage) from raw.githubusercontent.com and,
# when GitHub does not answer within three seconds, from jsDelivr's copy (TapirData.read in
# docs/assets/site.js). jsDelivr keeps a branch's file for up to 12 hours, so a visitor whose network
# reaches GitHub slowly saw data up to half a day old. jsDelivr's public purge address refreshes a file
# at once. A purge that fails only warns: the copy then follows within those 12 hours.
set -u
branch=$1
git diff-tree --root --no-commit-id --name-only -r HEAD | while read -r file; do
    if ! curl -fsS -m 20 -o /dev/null "https://purge.jsdelivr.net/gh/${GITHUB_REPOSITORY}@${branch}/${file}"; then
        echo "::warning::jsDelivr's copy of ${file} was not refreshed; it follows within 12 hours."
    fi
done
exit 0
