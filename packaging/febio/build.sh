#!/usr/bin/env bash
# Builds FEBio 4.13 (MIT), our solver for soft tissue and contact, and asks it for the list of its features.
# Run with `pixi run -e tools febio`. The programs land in .tools/febio/bin, the list in .tools/febio/catalogue.json.
set -euo pipefail
commit=32ae206ff4881dfb54f62296cd1558e58ed9fcc6
root=$(cd "$(dirname "$0")/../.." && pwd)
target="$root/.tools/febio"
have=$(cat "$target/commit" 2>/dev/null || true)
built=false
[ -n "$have" ] && [[ "$commit" == "$have"* ]] && built=true
$built && [ -f "$target/catalogue.json" ] && { echo "FEBio is already built"; exit 0; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git clone -q --filter=blob:none https://github.com/febiosoftware/FEBio.git "$work/src"
git -C "$work/src" checkout -q "$commit"
if ! $built; then
  options=(
    -DCMAKE_BUILD_TYPE=Release
    -DUSE_ZLIB=ON
    -DCMAKE_PREFIX_PATH="$CONDA_PREFIX"
    # FEBio uses std::find_if without including <algorithm>, which GCC 14 refuses.
    -DCMAKE_CXX_FLAGS="-include algorithm"
    # MKL gives FEBio its fast solver. It is not open source, but may be shared with a program.
    -DUSE_MKL=ON
    -DMKL_INC="$CONDA_PREFIX/include"
    -DMKL_LIB_DIR="$CONDA_PREFIX/lib"
    -DMKL_OMP_LIB="$CONDA_PREFIX/lib/libiomp5.so"
    -DCMAKE_EXE_LINKER_FLAGS=-fopenmp
  )
  cmake -S "$work/src" -B "$work/build" -G Ninja "${options[@]}"
  cmake --build "$work/build" -j "${JOBS:-$(nproc)}"
  mkdir -p "$target"
  cp -r "$work/build/bin" "$work/build/lib" "$target/"
  cp "$work"/src/LICENSE* "$target/" 2>/dev/null || true
  echo "$commit" > "$target/commit"
fi

# Our own small program, linked to FEBio's libraries. The catalogue is what FEBio answers, not what we wrote down.
"${CXX:-c++}" -std=c++20 -O1 -w -include algorithm -I"$work/src" "$root/packaging/febio/list_features.cpp" \
  -L"$target/lib" -lfebiolib -lfecore -Wl,--allow-shlib-undefined -Wl,--disable-new-dtags \
  -Wl,-rpath,'$ORIGIN/../lib' -Wl,-rpath,"$CONDA_PREFIX/lib" -o "$target/bin/list_features"
"$target/bin/list_features" "$work/catalogue.json"
cp "$work/catalogue.json" "$target/catalogue.json"
