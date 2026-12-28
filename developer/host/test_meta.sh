#!/bin/sh
# sh host/test_meta.sh [folder with GX80/GX85 JPEGs]   (from developer/): film name in the JPEG, see test_meta.c. Works on copies.
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
{ sed '/^#ifndef G9R_HOST/,$d' src/g9_rating.c; sed -n '/^int g9r_path_for_id/,/^}/p' src/g9_rating.c; sed -n '/^#define G9M_Q /,/^#endif/p' src/g9_rating.c | sed '/^#endif/d'; } > "$O/g9r.inc"
mkdir "$O/card"; if [ -n "$1" ]; then i=1; for f in "$1"/*.[Jj][Pp][Gg]; do cp "$f" "$O/card/$i.jpg"; i=$((i + 1)); done; fi
${CC:-cc} -O2 -w -Isrc -I"$O" -o "$O/t" host/test_meta.c; "$O/t" "$O/card"
