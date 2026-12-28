#!/bin/sh
# sh host/test_sav.sh [NOVA.CFG]   (from developer/): settings container test, see test_sav.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
sed -n '/^static int fs_write_steps/,/^}/p;/^int p_file_update/,/^}/p' src/fw.c | sed 's/(long long (\*)(fs_file \*, int, long long, int))(0x317902u | 1)/t_seek/' > "$O/test_sav_fw.inc"
R=; for f in p_file_read p_fopen p_fread p_fclose p_fseek p_fsize p_file_write p_file_remove p_recording p_ticks nova_raw_keys main; do R="$R -D$f=sim_$f"; done
CC="${CC:-cc} -O2 -w -DCUBE_HOST"
$CC $R -c host/sim.c -o "$O/sim.o"
$CC -Dp_file_write_all=sim_pfwa -Dp_file_update=sim_pfu -c host/sim_stubs.c -o "$O/stubs.o"
S=; for f in gfx menu pages looks assets lut3d cube opengate ui can filmdb lutc g9menu s9menu i18n snap; do S="$S src/$f.c"; done
$CC -I"$O" -Isrc -o "$O/t" host/test_sav.c "$O/sim.o" "$O/stubs.o" host/nm_mock.c $S
"$O/t" "$@" | grep -v '^patch \|^call ' | sort | uniq -c | sort -rn | head -30
"$O/t" "$@" > /dev/null
