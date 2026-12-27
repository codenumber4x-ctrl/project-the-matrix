#!/usr/bin/env bash
# Downloads Z-Anatomy, our stand-in body, and takes out its bones and muscles: 959 parts, 147 MB.
# "Z-Anatomy, CC BY-SA 4.0, https://www.z-anatomy.com, based on BodyParts3D"
# The shapes are never stored in this repository. They land in .anatomy/z-anatomy, in metres.
# The kidney and inner-ear models are for non-commercial use only, and are left out.
# Blender 5.3.0 (GPL, a separate program) reads the file. It lands in .tools/blender. Downloads:
# 87 MB and 407 MB.
set -euo pipefail
model=https://raw.githubusercontent.com/Z-Anatomy/Models-of-human-anatomy/4a317a3b751835be3f4dcbc5550d3b7cd2cb8e97/Z-Anatomy.zip
model_sum=e029688545627bd0214b269e1063143abb580aad72b2c2445d6d8a9a0d9da736
blender_url=https://download.blender.org/release/Blender5.3/blender-5.3.0-linux-x64.tar.xz
blender_sum=dacb8264197a3f7fda6001285a5a506fc97ee943881261c2c3bd63c882f22e05
expected=959
root=$(cd "$(dirname "$0")/../.." && pwd)
target="${MATRIX_ANATOMY:-$root/.anatomy}/z-anatomy"
blender="${MATRIX_TOOLS:-$root/.tools}/blender"
[ -f "$target/complete" ] && { echo "Z-Anatomy is already here"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

fetch() {  # address, SHA-256, file
  curl -fL --retry 4 -o "$3" "$1"
  echo "$2  $3" | sha256sum --check --quiet ||
    { echo "The file on the server has changed. Look at it before changing the sum in this script." >&2; exit 1; }
}

if [ "$(cat "$blender/sum" 2>/dev/null)" != "$blender_sum" ]; then
  fetch "$blender_url" "$blender_sum" "$work/blender.tar.xz"
  rm -rf "$blender"
  mkdir -p "$blender/bin"
  tar -xJf "$work/blender.tar.xz" -C "$blender/bin" --strip-components=1
  rm "$work/blender.tar.xz"
  echo "$blender_sum" > "$blender/sum"
fi

fetch "$model" "$model_sum" "$work/model.zip"
unzip -qoj "$work/model.zip" Z-Anatomy/Startup.blend -d "$work"
mkdir -p "$target"
# -Y keeps scripts stored in the model from running. Blender reports a failed script as success
# unless it is given --python-exit-code.
"$blender/bin/blender" -b --factory-startup --offline-mode -Y "$work/Startup.blend" --python-exit-code 1 \
  -P "$root/adapters/blender/export_anatomy.py" -- "$target" > "$work/blender.log" 2>&1 ||
  { tail -n 30 "$work/blender.log" >&2; exit 1; }
count=$(find "$target" -name '*.stl' | wc -l)
[ "$count" -eq "$expected" ] || { echo "Expected $expected parts, found $count" >&2; exit 1; }
touch "$target/complete"
echo "$count parts in $target"
