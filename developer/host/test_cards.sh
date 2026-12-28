#!/bin/sh
# sh host/test_cards.sh   (from developer/): the LUTs of the card, see test_cards.c. SAN="-fsanitize=address,undefined" for a checked run
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
R=; for f in p_file_read p_fopen p_fread p_fclose p_fseek p_fsize p_recording p_ticks nova_raw_keys fs_get_volume fs_find fs_find_close p_scratch p_lease p_unlease main; do R="$R -D$f=sim_$f"; done
CC="${CC:-cc} -O1 -g -w -DCUBE_HOST"
$CC $R -c host/sim.c -o "$O/sim.o" & A=$!
S=; for f in gfx menu pages looks assets lut3d cube opengate ui can filmdb lutc g9menu s9menu i18n snap; do S="$S src/$f.c"; done
$CC -Dnova_card_events=sim_ce -c host/sim_stubs.c -o "$O/stubs.o"; wait $A
$CC $SAN -Isrc -o "$O/t" host/test_cards.c "$O/sim.o" "$O/stubs.o" host/nm_mock.c $S
"$O/t" "$@" > "$O/log" 2>&1 || { tail -40 "$O/log"; exit 1; }
grep -v '^patch \|^call \|^write ' "$O/log"
