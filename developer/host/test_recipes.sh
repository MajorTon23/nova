#!/bin/sh
# sh host/test_recipes.sh <NOVALUTS.BIN>   (from developer/): recipe picker test, see test_recipes.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
R=; for f in p_file_read p_fopen p_fread p_fclose p_fseek p_fsize p_file_write p_file_remove p_recording p_ticks p_ip_hook grain_set grain_off grain_state g9g_hook_set g9g_hook_off \
  pstyle_restore_all_rows pstyle_restore_all_families pstyle_rows_of_style pstyle_row_ptrs pstyle_row_is_rom pstyle_install_curve pstyle_rom_family main; do R="$R -D$f=sim_$f"; done
CC="${CC:-cc} -O2 -w -DCUBE_HOST"
$CC $R -c host/sim.c -o "$O/sim.o"
S=; for f in gfx menu pages looks assets lut3d cube opengate ui can filmdb lutc g9menu s9menu i18n snap; do S="$S src/$f.c"; done
$CC $SAN -Isrc -o "$O/t" host/test_recipes.c "$O/sim.o" host/sim_stubs.c host/nm_mock.c $S
"$O/t" "$1" > "$O/log" || true; grep -v '^patch \|^call \|^write ' "$O/log" | sort | uniq -c | sort -rn | head -40
tail -1 "$O/log" | grep -q ' 0 failed'
