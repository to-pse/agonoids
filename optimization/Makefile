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
.PHONY: game-n24 game-rbase renderer renderer-test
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

# HIT LAB reproduces the tracked SDK images with the original 0.2.1 helpers.
LAB_REF := f522c6742967d1fc2c72f6b68aa1135d8471c6b7
LAB_HELPERS := src/setflag.asm src/textformat.c include/textformat.h
$(addprefix build/$(LAB_REF)/,$(LAB_HELPERS)) &: | build
	mkdir -p build/$(LAB_REF)
	git -C .. archive $(LAB_REF) $(LAB_HELPERS) | tar -x -C build/$(LAB_REF)

build/lab.o: lab.c build/vectors.inc $(HEADERS)
	$(CCEZ) $(FLAGS) -Oz -Wa,-march=ez80+full -c $< -o $@
build/textformat.o: build/$(LAB_REF)/src/textformat.c build/$(LAB_REF)/include/textformat.h | build
	$(CCEZ) $(FLAGS) -Oz -Wa,-march=ez80+full -c $< -o $@
build/setflag.o: build/$(LAB_REF)/src/setflag.asm | build
	$(TOOL)as -march=ez80+full $< -o $@
build/hit_adl.o: hit_adl.asm ../src/hit_adl.asm | build
	$(TOOL)as -march=ez80+full $< -o $@
build/main-%.o: main.c $(HEADERS) build/$(LAB_REF)/include/textformat.h | build
	$(CCEZ) $(FLAGS) -Ibuild/$(LAB_REF)/include -Oz -DOPT='"-$*"' -Wa,-march=ez80+full -c $< -o $@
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
	$(MAKE) -C .. BUILD=development HIT=$* NAME=agonoids OBJDIR=optimization/build/$*-obj BINDIR=optimization/build/$*

games: game-ref game-adl
	python3 -B audit.py build/ref/agonoids.map build/adl/agonoids.map
	mkdir -p build/game
	cp build/ref/agonoids.bin build/game/ago-ref.bin
	cp build/adl/agonoids.bin build/game/ago-adl.bin
	cd build/game && sha256sum ago-ref.bin ago-adl.bin > SHA256SUMS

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

STAGE2 := 66e08e11445eee0c013c2fd658cdaf029713ada7
game-n24: check-env | build
	mkdir -p build/stage2
	git -C .. archive $(STAGE2) Makefile include src | tar -x -C build/stage2
	$(MAKE) -C build/stage2 HIT=adl OBJDIR=../n24-obj BINDIR=../n24
	echo '275969c2ba17e34ac25c0f0005d497d7b590f796d51d8ceac283bdf8c1630d71  build/n24/agonoids.bin' | sha256sum -c -
	cmp build/n24/agonoids.bin physics/ago-n24.bin

physics: game-base game-n24
	python3 -B audit.py build/base/agonoids.map build/n24/agonoids.map
	cmp build/base/agonoids.bin physics/ago-base.bin
	cd physics && sha256sum -c SHA256SUMS

physics-test: physics build-cpu
	python3 -B physics_test.py

# Give the frozen Stage 2 game an equal-length label. All other bytes must match.
game-rbase: game-n24
	sed -i 's/^#define HIT_NAME "ADL NATIVE24"$$/#define HIT_NAME "ADL N24 BASE"/' build/stage2/src/main.c
	$(MAKE) -W src/main.c -C build/stage2 HIT=adl OBJDIR=../rbase-obj BINDIR=../rbase
	python3 -c 'from pathlib import Path; a=Path("physics/ago-n24.bin").read_bytes(); assert a.count(b"ADL NATIVE24")==1 and a.replace(b"ADL NATIVE24",b"ADL N24 BASE")==Path("build/rbase/agonoids.bin").read_bytes()'

STAGE3 := 6b7fb32480b5751f1a02e388a7b26fce526b5f4c
renderer: game-rbase game-adl
	python3 -B audit.py build/n24/agonoids.map build/rbase/agonoids.map build/adl/agonoids.map
	cd renderer && sha256sum -c SHA256SUMS
	cmp build/rbase/agonoids.bin renderer/rbase.bin
	# Reproduce the Console8 image first, then substitute only the font and version labels.
	mkdir -p build/stage3
	git -C .. archive $(STAGE3) Makefile include src | tar -x -C build/stage3
	$(MAKE) -W src/vectorfont.c -C build/stage3 HIT=adl
	cmp build/stage3/bin/agonoids.bin renderer/render.bin
	cp ../src/vectorfont.c build/stage3/src/
	$(MAKE) -W src/vectorfont.c -C build/stage3 HIT=adl
	python3 -c 'from pathlib import Path; a=Path("build/stage3/bin/agonoids.bin").read_bytes(); Path("build/render.bin").write_bytes(a.replace(b"0.2.0",b"0.2.1").replace(b"AGONOIDS   /   BENCHMARK",b"AGONOIDS 0.2.1 BENCHMARK"))'
	cmp build/adl/agonoids.bin build/render.bin

renderer-test: renderer build-cpu
	python3 -B renderer_test.py

trace: games game-combo build-cpu
	python3 -B game_trace.py

.PHONY: input-test highscore-test vdp-test font-test audio-test aspect-test rng-test attract-test
rng-test attract-test: build-cpu
	$(MAKE) -C .. BUILD=release
	$(MAKE) -C .. BUILD=development
	python3 -B $(subst -test,_test,$@).py

aspect-test: build-cpu
	$(MAKE) -C .. BUILD=development
	python3 -B aspect_test.py $(if $(I13A),"$(I13A)")

audio-test: build-cpu
	$(MAKE) -C .. BUILD=release
	$(MAKE) -C .. BUILD=development
	python3 -B audio_test.py $(if $(I12B),"$(I12B)")

input-test: games build-cpu
	python3 -B input_test.py

highscore-test: games build-cpu
	python3 -B highscore_test.py

vdp-test: games build-cpu
	python3 -B vdp_test.py

font-test: games build-cpu
	python3 -B font_test.py $(if $(I11A),"$(I11A)")

benchmark-test: games game-combo build-cpu
	python3 -B benchmark_test.py
	python3 -B benchmark_csv_test.py
