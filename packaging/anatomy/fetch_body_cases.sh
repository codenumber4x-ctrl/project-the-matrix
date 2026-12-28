#!/usr/bin/env bash
# Downloads the stored test cases of the whole body: shape, settings, mesh, and expected values of each of
# the 959 parts of Z-Anatomy, about 540 MB. They land in .anatomy/body-cases.
# "Z-Anatomy, CC BY-SA 4.0, https://www.z-anatomy.com, based on BodyParts3D"
# The dataset is private. Sign in once with `hf auth login`, or set HF_TOKEN.
set -euo pipefail
sums=1c525ed9539e277408cfb6d514affe1cadd67facb2c173258bfefec30d5b776c
root=$(cd "$(dirname "$0")/../.." && pwd)
target="${MATRIX_ANATOMY:-$root/.anatomy}/body-cases"
[ "$(cat "$target/complete" 2>/dev/null)" = "$sums" ] && { echo "The body cases are already here"; exit 0; }
mkdir -p "$target"
pixi exec --spec "huggingface_hub=2.8.*" hf download Numberfour/z-anatomy-meshes --repo-type dataset --local-dir "$target"
cd "$target"
{ echo "$sums  SHA256SUMS" | sha256sum --check --quiet && sha256sum --check --quiet SHA256SUMS; } ||
  { echo "The stored cases are not the ones this version was tested with. Look at them first." >&2; exit 1; }
echo "$sums" > complete
echo "959 body cases are in $target"
