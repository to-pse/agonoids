#!/bin/sh
# Copyright (C) 2026 Tobias Erichsen
# SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")"
cp "${AGONRUNTIME_ADDON_DIR:-../../../agonruntime-addon}/src/setflag.asm" src/setflag.asm
make clean
make
