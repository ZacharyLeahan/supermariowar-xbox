#!/usr/bin/env bash
# Run from any directory. Keep downloaded tools and game data outside the checkout.
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
cache=${SMW_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/supermariowar-xbox}
version=0.1.13
sdk_commit=153825f17511e8a5d9f98930883e79a006ff916a
toml_commit=be08ba2be2a964edcdb3d3e3ea8d100abc26f286
release=xodk_v${version}_linux_x86_64
mkdir -p "$cache"
cache=$(cd "$cache" && pwd)
sdk="$cache/$release/xodk"

checkout() {
    local url=$1 tag=$2 dir=$3 commit=$4
    if [[ ! -d "$dir/.git" ]]; then
        git clone --depth 1 --branch "$tag" "$url" "$dir"
    fi
    [[ $(git -C "$dir" rev-parse HEAD) == "$commit" ]] || { echo "Unexpected revision in $dir" >&2; exit 1; }
}

if [[ ! -f "$sdk/xodk.mk" ]]; then
    tmp=$(mktemp -d "$cache/download.XXXXXXXX")
    trap 'rm -rf "$tmp"' EXIT
    curl -fL --retry 3 "https://github.com/kooscode/xodk/releases/download/v$version/$release.zip" -o "$tmp/sdk.zip"
    python3 - "$tmp/sdk.zip" <<'PY'
import hashlib, sys, zipfile
from pathlib import Path
archive = Path(sys.argv[1])
if hashlib.sha256(archive.read_bytes()).hexdigest() != "e6e0d7d4e97f0d438773b00da7b185417a0106fd47a5d9fb04ff50ca0412c7e8":
    raise SystemExit("Unexpected XODK archive checksum")
with zipfile.ZipFile(archive) as sdk_zip:
    sdk_zip.extractall(archive.parent)
    for entry in sdk_zip.infolist():
        mode = (entry.external_attr >> 16) & 0o777
        if mode:
            (archive.parent / entry.filename).chmod(mode)
PY
    mv "$tmp/$release" "$cache/"
fi
checkout https://github.com/ToruNiina/toml11 v4.4.0 "$cache/toml11" "$toml_commit"
args=()
case "$(uname -s)-$(uname -m)" in
    Linux-x86_64) ;;
    *)
        # The release contains Linux host executables. Build its exact XBE converter for this host.
        checkout https://github.com/kooscode/xodk "v$version" "$cache/xodk-$version-src" "$sdk_commit"
        converter="$cache/cxbe-$version"
        case "$(uname -s)" in MSYS*|MINGW*) converter+=.exe ;; esac
        if [[ ! -x "$converter" ]]; then
            "${CXX_FOR_BUILD:-c++}" -O2 "$cache/xodk-$version-src"/tools/cxbe/*.cpp -o "$converter"
        fi
        args+=("CXBE=$converter")
        ;;
esac
cd "$repo"
make -f xbox/Makefile -j"${JOBS:-4}" XODK_DIR="$sdk" TOML11_DIR="$cache/toml11" "${args[@]}" "$@"
