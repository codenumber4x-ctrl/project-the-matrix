#!/usr/bin/env bash
# Builds fTetWild (MPL-2.0), which makes solid meshes from imperfect surfaces.
# Run with `pixi run -e tools ftetwild`. The program lands in .tools/ftetwild/bin.
set -euo pipefail
commit=8118f810478e0e65a7bf2d8cecdc5e203a876e97
root=$(cd "$(dirname "$0")/../.." && pwd)
target="$root/.tools/ftetwild"
[ "$(cat "$target/commit" 2>/dev/null)" = "$commit" ] && { echo "fTetWild is already built"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git init -q "$work/src"
git -C "$work/src" fetch -q --depth 1 https://github.com/wildmeshing/fTetWild "$commit"
git -C "$work/src" checkout -q FETCH_HEAD
cmake -S "$work/src" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="${CONDA_PREFIX:-}"
cmake --build "$work/build" -j "${JOBS:-$(nproc)}" --target FloatTetwild_bin
mkdir -p "$target/bin"
cp "$(find "$work/build" -name FloatTetwild_bin -type f | head -1)" "$target/bin/"
cp "$work"/src/LICENSE* "$target/"
echo "$commit" > "$target/commit"
