#!/bin/sh
# sh test/overlay/run.sh   (from developer/): NOVA's live-view overlays on the emulated camera screen, see emu_overlay.py. Needs GX80_ROOT and PY as test/ready.
set -e; D=$(pwd); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; S=${SRC:-src}
{ grep '^static int bc_state' $S/feat.c; sed -n '/^\/\* ---------- start-up indicator/,/^\/\* chip text:/p' $S/feat.c | sed '$d'; } > $T/chip.inc
sed -n '/^\/\* frame guides: aspect ratio/,/^}/p' $S/feat.c > $T/guide.inc
sed -n '/^int batt_mode;/,/^void feat_draw_batt/p' $S/feat.c | sed '$d' > $T/batt.inc
CF="--target=armv7a-none-eabi -mthumb -mcpu=cortex-a7 -mfloat-abi=soft -O2 -ffreestanding -fno-builtin -nostdlib -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-pic -mno-unaligned-access -Isdk -I$S -I$T -w"
for f in $S/hud.c $S/disp.c $S/ovl.c test/overlay/stub.c; do clang $CF -c $f -o $T/$(basename $f .c).o; done
printf 'ENTRY(test_entry)\nSECTIONS { . = 0x880000; .text : { *(.text.entry) *(.text*) *(.rodata*) } .data : { *(.data*) } .bss : { __bss_start = .; *(.bss*) *(COMMON) __bss_end = .; } }\n' > $T/t.ld
ld.lld -T $T/t.ld $T/*.o -o $T/t.elf; llvm-objcopy -O binary $T/t.elf $T/t.bin; llvm-nm $T/t.elf > $T/t.sym
${PY:-python3} test/overlay/emu_overlay.py $T $*
