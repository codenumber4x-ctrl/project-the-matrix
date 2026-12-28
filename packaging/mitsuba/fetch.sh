#!/usr/bin/env bash
# Gets the source of Mitsuba 3.10.0 (BSD-3), 2 MB. The program itself comes as a ready package, with
# `pixi install -e render`. Its own notes on each part stand in the source, and our list of settings is read
# from them. Nothing is built or changed. It lands in .tools/mitsuba/source.
set -euo pipefail
address=https://github.com/mitsuba-renderer/mitsuba3/archive/refs/tags/v3.10.0.tar.gz
sum=1e77672368b074334b8fa866827f49775b262410a2b718bd2a6af7b51d90ecb6
root=$(cd "$(dirname "$0")/../.." && pwd)
target="${MATRIX_TOOLS:-$root/.tools}/mitsuba"
[ "$(cat "$target/sum" 2>/dev/null)" = "$sum" ] && { echo "The source of Mitsuba is already here"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
curl -fL --retry 4 -o "$work/source.tar.gz" "$address"
echo "$sum  $work/source.tar.gz" | sha256sum --check --quiet
rm -rf "$target/source"
mkdir -p "$target/source"
tar -xzf "$work/source.tar.gz" -C "$target/source" --strip-components=1
echo "$sum" > "$target/sum"
echo "The source of Mitsuba is in $target/source"
