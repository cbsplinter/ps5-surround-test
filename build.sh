#!/usr/bin/env bash
# Builds the app folder app/PPSA99718 on Ubuntu/Debian. Everything is fetched into build/ (about 1 GB).
# Needs: git make pkg-config python3 python3-venv tar wget unzip curl zlib1g-dev clang-18 lld-18
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); w="$here/build"; mkdir -p "$w"
fetch() { [ -d "$w/$1" ] || { git init -q "$w/$1"; git -C "$w/$1" fetch -q --depth 1 "$2" "$3"; git -C "$w/$1" checkout -q FETCH_HEAD; }; }
fetch template https://github.com/drakmor/ps5-native-app-boilerplate 470695e0c557f99ff2df0e36e4df713c5e636526
# Its converter misplaces one part of the program (error CE-107750-0); the one in ProsperoStore is newer and correct.
fetch converter https://github.com/darkxex/ProsperoStore 45fddd644ebf813a1127bc1ab2d4b5e946d2ee7e
t="$w/template"; git -C "$t" checkout -q -- .
cp "$w"/converter/tooling/native/*.{cpp,hpp,ld,map} "$t/tooling/native/"
grep -qE '^ +\*;' "$t/tooling/native/app-symbols.map" || sed -i 's/^        _Zd\*;/&\n        *;/' "$t/tooling/native/app-symbols.map"
sed -i 's#--start-group "${pacbrew_libs\[@\]}"#"-L$sdk_root/target/lib" &#' "$t/tools/build.sh"
rm -rf "$t"/src/* "$t"/assets/* "$t"/sce_sys/*
cp "$here"/{main.c,native.c,audio_ps5.c,tone.c,audio.h} "$t/src/"
cp "$here"/{DejaVuSans.ttf,DejaVuSans-Bold.ttf,FONT-LICENSE.txt} "$t/assets/"
cp "$here"/{icon0.png,param.json} "$t/sce_sys/"
make -C "$t" PACBREW_PACKAGES="SDL2_ttf SDL2_gfx sdl2"
rm -rf "$here/app"; cp -r "$t/dist" "$here/app"; echo "Done: $here/app/PPSA99718"
