#!/bin/sh
# Clones each original repository in sources.tsv into sources/<folder>, at its pinned commit. A
# fifth column lists the only paths to check out, for repositories that are mostly images.
# With --check, lists the repositories whose default branch has moved past the pinned commit.
set -eu
cd "$(dirname "$0")/.."
tab="$(printf '\t')"
mkdir -p sources
grep -v '^#' sources.tsv | while IFS="$tab" read -r folder repository commit license paths; do
  [ -n "$folder" ] || continue
  if [ "${1:-}" = "--check" ]; then
    latest=$(git ls-remote "$repository" HEAD | cut -f1)
    [ "$latest" = "$commit" ] && echo "$folder is up to date" || echo "$folder has a newer commit: $latest"
    continue
  fi
  dir="sources/$folder"
  [ -d "$dir/.git" ] || { git init -q "$dir" && git -C "$dir" remote add origin "$repository"; }
  if [ -n "${paths:-}" ]; then
    # shellcheck disable=SC2086 # the paths are split on purpose
    git -C "$dir" sparse-checkout set --no-cone $paths
    git -C "$dir" fetch -q --depth 1 --filter=blob:none origin "$commit"
  else
    git -C "$dir" fetch -q --depth 1 origin "$commit"
  fi
  git -C "$dir" -c advice.detachedHead=false checkout -q FETCH_HEAD
  echo "$folder at $commit ($license)"
done
