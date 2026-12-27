#!/usr/bin/env bash
# Draws the Corne MX screens on the PC, without flashing. Needs Docker and git.
# Usage: tools/screen-preview/preview.sh [output.html]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
shield=$here/../../boards/shields/corne_mx
out=${1:-$here/preview.html}
cache=${XDG_CACHE_HOME:-$HOME/.cache}/corne-screen-preview
rev=8a6a2d1d29d17d1e4bdc94c243c146a39d635fdd # LVGL revision used by ZMK v0.3

mkdir -p "$cache"
if [ ! -f "$cache/$rev/lvgl.h" ]; then
    rm -rf "$cache/tmp" && git init -q "$cache/tmp"
    git -C "$cache/tmp" fetch -q --depth 1 https://github.com/zmkfirmware/lvgl.git "$rev" ||
        git -C "$cache/tmp" fetch -q --depth 1 https://github.com/zephyrproject-rtos/lvgl.git "$rev"
    git -C "$cache/tmp" checkout -q FETCH_HEAD
    mv "$cache/tmp" "$cache/$rev"
fi

docker run --rm -u "$(id -u):$(id -g)" -v "$cache:/cache" -v "$shield:/shield:ro" -v "$here:/tool:ro" \
    zmkfirmware/zmk-build-arm:stable bash -euc '
    L=/cache/'"$rev"'
    F="-O1 -DLV_CONF_SKIP -DLV_COLOR_DEPTH=1 -DLV_FONT_MONTSERRAT_12=1 -DLV_FONT_MONTSERRAT_14=1 -DLV_FONT_MONTSERRAT_20=1 -DLV_FONT_UNSCII_8=1 -I$L"
    key=$(echo "$F" | md5sum | cut -c1-8)
    lib=/cache/lvgl-$key.a
    if [ ! -f $lib ]; then
        o=$(mktemp -d); cd $o
        find $L/src -name "*.c" | xargs -P 8 -I{} sh -c "gcc -w $F -c {} -o \$(echo {} | md5sum | cut -c1-16).o"
        ar rcs $lib.tmp *.o && mv $lib.tmp $lib
    fi
    gcc -Wall -Wno-unused-parameter $F -I/shield /tool/render.c /shield/screens.c /shield/home.c $lib -lm -o /tmp/render
    /tmp/render /cache/frames.bin'

python3 -I "$here/make_page.py" "$cache/frames.bin" "$here/template.html" "$out"
echo "Wrote $out"
