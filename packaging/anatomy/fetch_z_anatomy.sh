#!/usr/bin/env bash
# Downloads Z-Anatomy, our stand-in body, and takes out its bones and muscles: 959 parts, 147 MB.
# "Z-Anatomy, CC BY-SA 4.0, https://www.z-anatomy.com, based on BodyParts3D"
# The shapes are never stored in this repository. They land in .anatomy/z-anatomy, in metres.
# The kidney model is for non-commercial use only, and is left out. The ear has its own script, fetch_ear.sh.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
target="${MATRIX_ANATOMY:-$root/.anatomy}/z-anatomy"
[ -f "$target/complete" ] && { echo "Z-Anatomy is already here"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
source "$root/packaging/anatomy/z_anatomy_files.sh"
take_out export_anatomy.py "$target"
count_parts "$target" 959
