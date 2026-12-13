#!/bin/sh
set -eu
cd "$(dirname "$0")"
cp ../../src/setflag.asm src/setflag.asm
make clean
make
