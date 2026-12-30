#!/bin/sh
# sh host/test_batt.sh   (from developer/): the battery tag's %, see test_batt.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
sed -n '/^int batt_mode;/,/^void feat_draw_batt/p' src/feat.c | sed '$d' > "$O/batt.inc"
${CC:-cc} -O2 -w $SAN -I"$O" -o "$O/t" host/test_batt.c && "$O/t"
