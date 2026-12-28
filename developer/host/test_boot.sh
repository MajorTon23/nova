#!/bin/sh
# sh host/test_boot.sh   (from developer/): when NOVA starts and when it stays out (NOVA.RUN), see test_boot.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
sed -n '/^enum { BM_CLEAN/,/^static int fw_ready/p' src/fw.c | sed '$d' > "$O/boot.inc"
${CC:-cc} -O1 -g -fsanitize=address,undefined -Wall -Wno-unused-function -I"$O" -o "$O/t" host/test_boot.c; "$O/t"
