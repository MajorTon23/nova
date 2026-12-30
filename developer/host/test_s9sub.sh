#!/bin/sh
# sh host/test_s9sub.sh   (from developer/): switches and choices on the sub-pages of the camera-style menu, see test_s9sub.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
CC="${CC:-cc} -O2 -w -DCUBE_HOST"; $CC -Dmain=sim_main -c host/sim.c -o "$O/sim.o"
S=; for f in gfx menu pages feat looks assets lut3d cube opengate ui can filmdb lutc g9menu i18n snap; do S="$S src/$f.c"; done
$CC $SAN -Isrc -o "$O/t" host/test_s9sub.c "$O/sim.o" host/sim_stubs.c host/nm_mock.c $S
"$O/t" > "$O/log" || true; grep -v '^patch \|^call \|^write ' "$O/log" | cut -c1-200 | head -60
tail -1 "$O/log" | grep -q ' 0 failed'
