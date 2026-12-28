# For the two scripts that take shapes out of Z-Anatomy. They source this file. Needs $root and $work.
# Blender 5.3.0 (GPL, a separate program) reads the model. It lands in .tools/blender. Downloads: 407 MB
# for Blender, 87 MB for the model. Set Z_ANATOMY_FILE to a Startup.blend you already have to skip the second.
model=https://raw.githubusercontent.com/Z-Anatomy/Models-of-human-anatomy/4a317a3b751835be3f4dcbc5550d3b7cd2cb8e97/Z-Anatomy.zip
model_sum=e029688545627bd0214b269e1063143abb580aad72b2c2445d6d8a9a0d9da736
model_file_sum=9f08a17ea0115fed80b2a73ecdf0a1bc2ab2f6956f37c593ce23d513ea35afcd
blender_url=https://download.blender.org/release/Blender5.3/blender-5.3.0-linux-x64.tar.xz
blender_sum=dacb8264197a3f7fda6001285a5a506fc97ee943881261c2c3bd63c882f22e05
blender="${MATRIX_TOOLS:-$root/.tools}/blender"

expect() {  # SHA-256, file
  echo "$1  $2" | sha256sum --check --quiet ||
    { echo "This is not the file these scripts were made for. Look at it before changing the sum." >&2; exit 1; }
}

fetch() {  # address, SHA-256, file
  curl -fL --retry 4 -o "$3" "$1"
  expect "$2" "$3"
}

take_out() {  # script in adapters/blender, target folder
  if [ "$(cat "$blender/sum" 2>/dev/null)" != "$blender_sum" ]; then
    fetch "$blender_url" "$blender_sum" "$work/blender.tar.xz"
    rm -rf "$blender"
    mkdir -p "$blender/bin"
    tar -xJf "$work/blender.tar.xz" -C "$blender/bin" --strip-components=1
    rm "$work/blender.tar.xz"
    echo "$blender_sum" > "$blender/sum"
  fi
  local file="${Z_ANATOMY_FILE:-}"
  if [ -z "$file" ]; then
    fetch "$model" "$model_sum" "$work/model.zip"
    unzip -qoj "$work/model.zip" Z-Anatomy/Startup.blend -d "$work"
    file="$work/Startup.blend"
  fi
  expect "$model_file_sum" "$file"
  mkdir -p "$2"
  # -Y keeps scripts stored in the model from running. Blender reports a failed script as success
  # unless it is given --python-exit-code.
  "$blender/bin/blender" -b --factory-startup --offline-mode -Y "$file" --python-exit-code 1 \
    -P "$root/adapters/blender/$1" -- "$2" > "$work/blender.log" 2>&1 ||
    { tail -n 30 "$work/blender.log" >&2; exit 1; }
}

count_parts() {  # folder, expected number
  local count
  count=$(find "$1" -name '*.stl' | wc -l)
  [ "$count" -eq "$2" ] || { echo "Expected $2 parts, found $count" >&2; exit 1; }
  touch "$1/complete"
  echo "$count parts in $1"
}
