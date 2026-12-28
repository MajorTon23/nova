#!/bin/sh
# sh host/test_playback.sh [folder with GX80/GX85 JPEGs]   (from developer/): the preview check and the marker hook of src/playback.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
sed 's/((int (\*)(const u32 \*, u32, u8 \*, u32 \*))READ)/fw_read/; s/(const u8 \*)st\[0\]/(BASE + st[0])/; s/(u32)p & 3/(unsigned long)p \& 3/' src/playback.c > "$O/pb.inc"
${CC:-cc} -O1 -g -fsanitize=address,undefined -w -Isrc -I"$O" -o "$O/t" host/test_playback.c; "$O/t" "$@"
