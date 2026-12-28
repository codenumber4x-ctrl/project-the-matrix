#!/usr/bin/env bash
# Downloads Z-Anatomy and takes out both ears and the hearing path of the brain: 74 parts, 5 MB.
# NON-COMMERCIAL. "Anatomy of the Inner Ear - by University of Dundee School of Medicine - CC-BY-NC-SA 4.0",
# from "Z-Anatomy - The libre 3D atlas of anatomy - CC-BY-SA 4.0". See docs/decisions/0026.
# The shapes land in .anatomy/ear, in metres, apart from all others. Do not store them in this repository,
# share them, or sell anything made from them.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
target="${MATRIX_ANATOMY:-$root/.anatomy}/ear"
[ -f "$target/complete" ] && { echo "The ear is already here"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
source "$root/packaging/anatomy/z_anatomy_files.sh"
take_out export_ear.py "$target"
count_parts "$target" 74
