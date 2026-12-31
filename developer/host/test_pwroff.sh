#!/bin/sh
# sh host/test_pwroff.sh   (from developer/): the switching-off test of src/pwroff.h, see test_pwroff.c
set -e
O=$(mktemp -d); trap 'rm -rf "$O"' EXIT
${CC:-cc} -O1 -g -fsanitize=address,undefined -Wall -Werror -Isrc -o "$O/t" host/test_pwroff.c; "$O/t"
