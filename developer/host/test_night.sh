#!/bin/sh
# sh host/test_night.sh   (from developer/): Night mode on a NOVA Fn button, see test_night.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
CC="${CC:-cc} -O2 -w -DCUBE_HOST"; $CC -Dmain=sim_main -c host/sim.c -o "$O/sim.o"
sed 's/checks\[/checks_fw[/g; s/sizeof(checks)/sizeof(checks_fw)/g' src/g9_night.c > "$O/night_real.inc"
grep -v '^int  g9_night_\(init\|active\)(void) { return 0; }' src/g9menu.c > "$O/g9menu_nostub.inc"
[ "$(wc -l < src/g9menu.c)" -eq $(($(wc -l < "$O/g9menu_nostub.inc") + 2)) ]
S=; for f in gfx pages feat looks assets lut3d cube opengate ui can filmdb lutc menu s9menu i18n snap; do S="$S src/$f.c"; done
$CC $SAN -Isrc -I"$O" -o "$O/t" host/test_night.c "$O/sim.o" host/sim_stubs.c host/nm_mock.c $S
"$O/t" > "$O/log" || true; grep '^FAIL\|^test_night' "$O/log" | head -40
tail -1 "$O/log" | grep -q ' 0 failed'
