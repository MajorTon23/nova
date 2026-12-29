#!/bin/sh
# sh host/test_keys.sh [old fw.c]   (from developer/): shortcut keys test, see test_keys.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
cut_keys() { echo "static st S;"; sed -n '/^#define QN 32/,/^static int install_key_hook/p' "$1" | sed '$d' |
  perl -pe "s/\b(QN|HOLD_SCANS|OP_NOVA|OP_CLASSIC|OP_FILM|OP_LUT|OP_RECIPE|OP_FN|COMBO_KEY|combo_key|q_keys|q_head|q_tail|q_push|prev_raw|hold_scans|hold_key|hold_op|replay_bits|replay_scans|wait_release|rep_scans|combo_fired|inject_mask|bd_bits|bd_scans|nova_block_flip|p_key_inject|key_after)\b/$2_\$1/g"; }
cut_keys src/fw.c new > "$O/keys_new.inc"; D=
# the part of NOVA's task that opens and closes the menu, and the requests from NOVA Fn
grep '^void nova_request_\(open\|recipe\)' src/fw.c > "$O/req.inc"
sed -n '/int had_input = 0, nk = 0;/,/if (!S.open && menu_is_open()) menu_close();/p' src/fw.c > "$O/loop.inc"
[ "$(wc -l < "$O/req.inc")" -eq 2 ] && [ "$(wc -l < "$O/loop.inc")" -gt 20 ]
for f in req loop; do perl -pi -e 's/\b(QN|OP_NOVA|OP_CLASSIC|OP_FILM|OP_LUT|OP_RECIPE|q_keys|q_head|q_tail|q_push)\b/new_$1/g' "$O/$f.inc"; done
if [ -n "$1" ]; then cut_keys "$1" old > "$O/keys_old.inc"; D=-DKEYS_OLD; fi
${CC:-cc} -O2 -w $D -I"$O" -o "$O/t" host/test_keys.c && "$O/t"
