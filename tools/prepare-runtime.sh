#!/usr/bin/env bash
# Apply Live patches to a fresh export, never to the AnyWin checkout.
set -euo pipefail
[[ $# == 1 ]] || { echo 'usage: bash tools/prepare-runtime.sh NEW_DIRECTORY' >&2; exit 1; }
root=$(cd "$(dirname "$0")/.." && pwd -P)
mkdir -- "$1"
src=$(cd "$1" && pwd -P)
if [[ -e "$root/.git" ]]; then
    pin=$(git -C "$root" rev-parse --verify :anywin)
    repo=$root/anywin
    if [[ ! -e "$repo/.git" ]] || ! git -C "$repo" cat-file -e "$pin^{commit}" 2>/dev/null; then
        git -C "$root" submodule update --init --checkout -- anywin
    fi
else
    # Source ZIPs lack the gitlink. Keep this fallback in sync with it.
    pin=7d426fbbffe4546d0f925fcef544d3aa2799cf55
    url=$(git config -f "$root/.gitmodules" --get submodule.anywin.url)
    repo=$(mktemp -d "$src/.anywin.XXXXXXXX")
    trap 'rm -rf -- "$repo"' EXIT
    git init -q --bare "$repo"
    git -C "$repo" fetch -q --no-tags --depth=1 "$url" "$pin"
fi
git -C "$repo" archive "$pin" Makefile LICENSE NOTICE runtime tool tools tests todo.exe | tar -xf - -C "$src"

# The destination may be inside the parent repository.
export GIT_CEILING_DIRECTORIES="$(dirname "$src")"
git -C "$src" apply "$root/patches/01-live-runtime.patch" "$root/patches/02-regression-tests.patch"
cp -p "$root"/tests/*.{c,sh} "$src/tests/"
