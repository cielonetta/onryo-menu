#!/usr/bin/env bash
# Tests the built hooks in a copy of the game; pictures go to shots/.
cd "$(dirname "$0")"; mkdir -p shots
wsl -- sh -c 'gcc -g -O1 -Wall -Wextra -o /tmp/th test_hook.c -lm && timeout 50 /tmp/th ../dump/eboot.dump hook.bin far.bin const.bin table.bin shots'
