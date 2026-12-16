# SPDX-License-Identifier: GPL-3.0-or-later
# HIT LAB and optional A/B builds. Separate object directories for each game.
PREFIX := $(shell agondev-config --prefix)
TOOL := $(PREFIX)/bin/ez80-none-elf-
CCEZ := $(TOOL)clang
FLAGS := -target ez80-none-elf -DAGONDEV -nostdinc -isystem $(PREFIX)/include -Ibuild \
         -mllvm -z80-gas-style -mllvm -z80-print-zero-offset -Wall -Wextra
LD := $(TOOL)ld
LINK := -defsym=RAM_START=0x040000 -defsym=RAM_SIZE=0x070000 -defsym=STACKTOP=0x0B0000 \
        -defsym=_has_exit_handler=0 -T $(PREFIX)/config/linker.conf --oformat binary
LEVELS := Oz Os O2 O3
BINS := $(LEVELS:%=bin/hit-%.bin)
HEADERS := collision.h probes.h lab.h ../include/autopilot.h ../include/hit.h
COMMON := build/lab.o build/setflag.o build/hit_adl.o build/textformat.o
OBJECTS := $(LEVELS:%=build/main-%.o) $(LEVELS:%=build/hit-%.o) $(LEVELS:%=build/probes-%.o) $(COMMON)
.PHONY: all test check-env codegen cpu games trace benchmark-test game-ref game-adl game-combo game-base physics physics-test
all: check-env $(BINS) codegen
	cd bin && sha256sum hit-*.bin > SHA256SUMS

check-env:
	@test "$$(basename "$$(realpath "$(PREFIX)")")" = agondev-0.23
	@$(CCEZ) --version | head -1
	@python3 -c 'from pathlib import Path; ref=next(x for x in Path("../src/main.c").read_text().splitlines() if x.startswith("static int hit(")); assert ref.replace("static int hit(", "int hit_ref(") in Path("hit.c").read_text(), "reference drift"'

build bin:
	mkdir -p $@

build/vectors.inc: vectors.py | build
	python3 -B $<

build/lab.o: lab.c build/vectors.inc $(HEADERS)
	$(CCEZ) $(FLAGS) -Oz -Wa,-march=ez80+full -c $< -o $@
build/textformat.o: ../src/textformat.c ../include/textformat.h | build
	$(CCEZ) $(FLAGS) -Oz -Wa,-march=ez80+full -c $< -o $@
build/setflag.o: ../src/setflag.asm | build
	$(TOOL)as -march=ez80+full $< -o $@
build/hit_adl.o: hit_adl.asm ../src/hit_adl.asm | build
	$(TOOL)as -march=ez80+full $< -o $@
build/main-%.o: main.c $(HEADERS) ../include/textformat.h | build
	$(CCEZ) $(FLAGS) -Oz -DOPT='"-$*"' -Wa,-march=ez80+full -c $< -o $@
build/hit-%.o: hit.c $(HEADERS) | build
	$(CCEZ) $(FLAGS) -$* -Wa,-march=ez80+full -c $< -o $@
build/probes-%.o: probes.c probes.h | build
	$(CCEZ) $(FLAGS) -$* -Wa,-march=ez80+full -c $< -o $@
bin/hit-%.bin: build/main-%.o build/hit-%.o build/probes-%.o $(COMMON) | bin
	$(LD) $(LINK) -Map=build/hit-$*.map -o $@ $^ -L$(PREFIX)/lib -lagon
	$(PREFIX)/bin/agondev-setname $@

build/host-%: lab.c hit.c probes.c $(HEADERS) build/vectors.inc
	$(CC) -std=c11 -Wall -Wextra -Werror -Ibuild -$* lab.c hit.c probes.c -o $@
build/sanitize: lab.c hit.c probes.c $(HEADERS) build/vectors.inc
	$(CC) -std=c11 -O1 -g -Ibuild -fsanitize=undefined,address -fno-sanitize-recover=all lab.c hit.c probes.c -o $@
test: check-env $(LEVELS:%=build/host-%) build/sanitize
	@set -e; for t in $(LEVELS:%=build/host-%) build/sanitize; do echo "$$t"; ./$$t; done

codegen: $(OBJECTS) $(BINS) repro.c codegen.py
	python3 -B codegen.py

cpu: $(BINS) build-cpu
	python3 -B cpu.py

.PHONY: build-cpu
build-cpu: | build
	@test -f "$(CEMU)/cpu.c" || { echo "Set CEMU to CEmu/core"; exit 1; }
	$(CC) -std=gnu11 -O3 -fPIC -shared -I"$(CEMU)" cpu_adapter.c "$(CEMU)/cpu.c" "$(CEMU)/registers.c" -o build/cpu.so

game-ref game-adl game-combo: game-%: check-env | build
	$(MAKE) -C .. HIT=$* NAME=agonoids OBJDIR=optimization/build/$*-obj BINDIR=optimization/build/$*

games: game-ref game-adl
	python3 -B audit.py build/ref/agonoids.map build/adl/agonoids.map
	mkdir -p game
	cp build/ref/agonoids.bin game/ago-ref.bin
	cp build/adl/agonoids.bin game/ago-adl.bin
	cd game && sha256sum ago-ref.bin ago-adl.bin > SHA256SUMS

# The hardware baseline is frozen, not a second physics implementation in main.c.
# Reproduce the original file first, then change only its result-page label.
STAGE1 := fd6c816fd758589a032fdfadadbbc8f6f7ed7cff
game-base: check-env | build
	mkdir -p build/stage1
	git -C .. archive $(STAGE1) Makefile include src | tar -x -C build/stage1
	$(MAKE) -W src/main.c -C build/stage1 HIT=adl OBJDIR=../base-obj BINDIR=../base
	echo 'cb8294665353df43f99209fd5d6e80913233a5ded8bd37d11982c7619ec6f031  build/base/agonoids.bin' | sha256sum -c -
	sed -i 's/^#define HIT_NAME "ADL"$$/#define HIT_NAME "ADL BASE"/' build/stage1/src/main.c
	$(MAKE) -W src/main.c -C build/stage1 HIT=adl OBJDIR=../base-obj BINDIR=../base

physics: game-base game-adl
	python3 -B audit.py build/base/agonoids.map build/adl/agonoids.map
	mkdir -p physics
	cp build/base/agonoids.bin physics/ago-base.bin
	cp build/adl/agonoids.bin physics/ago-n24.bin
	cd physics && sha256sum ago-base.bin ago-n24.bin > SHA256SUMS

physics-test: physics build-cpu
	python3 -B physics_test.py

trace: games game-combo build-cpu
	python3 -B game_trace.py

benchmark-test: games game-combo build-cpu
	python3 -B benchmark_test.py
