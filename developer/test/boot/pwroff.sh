#!/bin/sh
# sh test/boot/pwroff.sh   (from developer/, after build.sh with FLAVOUR=both or test): see emu_pwroff.py. Needs GX80_ROOT (own firmware v1.2,
# decrypted) and PY with unicorn. The RAM dumps emu.py asks for are replaced by zeros: this test sets the few words it needs.
set -e; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; mkdir -p "$T/dumps" "$T/tmp/dayVLOG/out"
for d in decrypted_v12 decrypted_v12loader; do ln -s "$GX80_ROOT/$d" "$T/$d"; done
for f in live_data_1d00000 live_heap_2100000 live_3a00000; do head -c 65536 /dev/zero > "$T/dumps/$f.bin"; done
head -c 8192 /dev/zero > "$T/tmp/dayVLOG/out/VLOGL_LIFT.GX3"
OUTD="$T/o" GX80_ROOT="$T" ${PY:-python3} test/boot/emu_pwroff.py
