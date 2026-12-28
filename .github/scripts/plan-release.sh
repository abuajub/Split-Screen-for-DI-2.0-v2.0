#!/usr/bin/env bash
# Decides what the release workflow publishes. Writes to $GITHUB_OUTPUT:
#   version    empty = nothing to release
#   body_file  description of the merged pull request (empty in a manual release)
set -euo pipefail

skip() {
  echo "No release: $1"
  echo "No release: $1" >>"$GITHUB_STEP_SUMMARY"
  exit 0
}

if [ -n "${MANUAL:-}" ]; then
  version=${MANUAL#v}
  [[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "Invalid version: use x.y.z" >&2; exit 1; }
  if git rev-parse -q --verify "refs/tags/v$version" >/dev/null; then
    echo "v$version already exists" >&2
    exit 1
  fi
  echo "version=$version" >>"$GITHUB_OUTPUT"
  exit 0
fi

# Running the workflow again for a commit that was already released must not publish it twice.
done_tag=$(git tag --points-at "$GITHUB_SHA" -l 'v*' | head -n 1)
[ -z "$done_tag" ] || skip "this commit is already $done_tag"

# GitHub can take a few seconds to link the commit to its pull request.
pr=$RUNNER_TEMP/pr.json
for try in 1 2 3 4 5; do
  gh api "repos/$GITHUB_REPOSITORY/commits/$GITHUB_SHA/pulls" \
    --jq '[.[] | select(.merged_at != null and .base.ref == "main")][0] // empty' >"$pr"
  [ ! -s "$pr" ] || break
  [ "$try" = 5 ] || sleep "${RETRY_SECONDS:-5}"
done
[ -s "$pr" ] || skip "this commit did not come from a pull request"

branch=$(jq -r .head.ref "$pr")
version=$(bash "$(dirname "$0")/next-version.sh" "$branch")
[ -n "$version" ] || skip "the branch prefix does not release (use fix/, feat/ or major/)"

jq -r '.body // ""' "$pr" >"$RUNNER_TEMP/pr-body.md"
[ -n "$(tr -d '[:space:]' <"$RUNNER_TEMP/pr-body.md")" ] || jq -r .title "$pr" >"$RUNNER_TEMP/pr-body.md"
{
  echo "version=$version"
  echo "body_file=$RUNNER_TEMP/pr-body.md"
} >>"$GITHUB_OUTPUT"
echo "Releasing v$version" | tee -a "$GITHUB_STEP_SUMMARY"
