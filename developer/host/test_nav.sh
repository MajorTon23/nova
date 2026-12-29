#!/bin/sh
# sh host/test_nav.sh   (from developer/): the highlight on every list of the menu, see test_nav.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
CC="${CC:-cc} -O2 -w -DCUBE_HOST"; $CC -Dmain=sim_main -c host/sim.c -o "$O/sim.o"
S=; for f in gfx pages feat looks assets lut3d cube opengate ui can filmdb lutc g9menu s9menu i18n snap; do S="$S src/$f.c"; done
$CC $SAN -Isrc -o "$O/t" host/test_nav.c "$O/sim.o" host/sim_stubs.c host/nm_mock.c $S
"$O/t" > "$O/log" || true; grep -v '^patch \|^call \|^write ' "$O/log" | cut -c1-200 | head -60
tail -1 "$O/log" | grep -q ' 0 failed'
