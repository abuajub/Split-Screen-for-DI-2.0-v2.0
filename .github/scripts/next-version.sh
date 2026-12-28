#!/usr/bin/env bash
# next-version.sh <branch>
# Prints the version a merge of <branch> would release, or nothing if that branch does not release.
#
#   fix/...  hotfix/...  ->  x.y.Z+1
#   feat/...             ->  x.Y+1.0
#   major/...            ->  X+1.0.0
#   anything else (chore/, docs/, ...) -> no release
#
# The current version is the highest vX.Y.Z tag: there is no version file to update.
set -euo pipefail

case "${1:-}" in
  fix/* | hotfix/*) bump="patch" ;;
  feat/*) bump="minor" ;;
  major/*) bump="major" ;;
  *) exit 0 ;;
esac

last=$(git tag -l 'v*' | grep -E '^v[0-9]+\.[0-9]+\.[0-9]+$' | sort -V | tail -n 1 || true)
if [ -z "$last" ]; then
  echo "No vX.Y.Z tag yet. Publish the first release by hand: Actions > Release > Run workflow." >&2
  exit 1
fi

IFS=. read -r major minor patch <<<"${last#v}"
case "$bump" in
  patch) patch=$((patch + 1)) ;;
  minor) minor=$((minor + 1)) patch=0 ;;
  major) major=$((major + 1)) minor=0 patch=0 ;;
esac
echo "$major.$minor.$patch"
