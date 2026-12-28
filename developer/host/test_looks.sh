#!/bin/sh
# sh host/test_looks.sh   (from developer/): saved film by name, stable film numbers, films without a table; see test_looks.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
R=; for f in p_file_read p_fopen p_fread p_fclose p_fseek p_fsize p_file_write p_file_remove p_recording p_ticks nova_raw_keys main; do R="$R -D$f=sim_$f"; done
D="-Dn_looks=tn_looks -Dlooks=tlooks"; CC="${CC:-cc} -w -DCUBE_HOST"
$CC -O2 $R $D -c host/sim.c -o "$O/sim.o"
$CC -O2 -Dp_file_write_all=sim_pfwa -Dp_file_update=sim_pfu -c host/sim_stubs.c -o "$O/stubs.o"
$CC -O0 $D -Isrc -c host/test_looks.c -o "$O/t.o"
S=; for f in gfx menu pages assets lut3d cube opengate ui can filmdb lutc g9menu s9menu i18n snap; do S="$S src/$f.c"; done
printf '#undef n_looks\n#undef looks\n#define n_looks hdr_n\n#define looks hdr_l\n#include "looks.h"\nint tn_looks; look tlooks[140];\n' > "$O/tab.c"
$CC -O2 -Isrc -c src/looks.c -o "$O/looks.o"; $CC -O0 -Isrc -c "$O/tab.c" -o "$O/tab.o"
$CC -O0 $D -Isrc -o "$O/t" "$O/t.o" "$O/tab.o" "$O/looks.o" "$O/sim.o" "$O/stubs.o" host/nm_mock.c $S 2> "$O/e" || { cat "$O/e"; exit 1; }
"$O/t" | grep -v '^patch \|^call ' | sort | uniq -c | sort -rn | head -30
"$O/t" > /dev/null
