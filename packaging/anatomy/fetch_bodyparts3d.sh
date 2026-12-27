#!/usr/bin/env bash
# Downloads BodyParts3D, the scans that Z-Anatomy was made from: 2,234 parts, 137 MB.
# "BodyParts3D, (c) The Database Center for Life Science licensed under CC Attribution 4.0 International"
# The shapes are never stored in this repository. They land in .anatomy/bodyparts3d.
set -euo pipefail
base=https://dbarchive.biosciencedbc.jp/data/bodyparts3d/LATEST
name=isa_BP3D_4.0_obj_99
sum=ac7d9ab0b3d75b4c75445f0f39e3782f309bbb321d2191f449773107ae504793
root=$(cd "$(dirname "$0")/../.." && pwd)
target="${MATRIX_ANATOMY:-$root/.anatomy}/bodyparts3d"
[ -f "$target/complete" ] && { echo "BodyParts3D is already here"; exit 0; }
mkdir -p "$target"
curl -fL --retry 4 -o "$target/$name.zip" "$base/$name.zip"
echo "$sum  $target/$name.zip" | sha256sum --check --quiet ||
  { echo "The file on the server has changed. Look at it before changing the sum in this script." >&2; exit 1; }
unzip -qoj "$target/$name.zip" '*.obj' -d "$target/obj"
curl -fsL --retry 4 -o "$target/isa_element_parts.txt" "$base/isa_element_parts.txt"
rm "$target/$name.zip"
touch "$target/complete"
echo "$(ls "$target/obj" | wc -l) shapes in $target"
