# Copyright (C) 2026 Tobias Erichsen
# SPDX-License-Identifier: GPL-3.0-or-later

NAME=agonoids
LDHAS_ARG_PROCESSING=1
LDHAS_EXIT_HANDLER=1

BUILD ?= release
ifeq ($(BUILD),release)
PROFILE_SUFFIX :=
else ifeq ($(BUILD),development)
PROFILE_SUFFIX := -development
else
$(error BUILD must be release or development)
endif
override CONFIG := $(BUILD)

# Default: tested ADL kernel. Keep C variants out of the default object tree.
HIT ?= adl
ifeq ($(HIT),ref)
HIT_FLAG := -DAGONOIDS_HIT_REF
else ifeq ($(HIT),combo)
HIT_FLAG := -DAGONOIDS_HIT_COMBO
else ifneq ($(HIT),adl)
$(error HIT must be adl, ref or combo)
endif
ifneq ($(HIT),adl)
NAME=ago-$(HIT)
HIT_SUFFIX := /$(HIT)
endif

# Set paths before the SDK expands its rules. Comparison builds supply their own.
ifneq ($(origin OBJDIR),command line)
override OBJDIR := obj$(PROFILE_SUFFIX)$(HIT_SUFFIX)
endif
ifneq ($(origin BINDIR),command line)
override BINDIR := bin$(PROFILE_SUFFIX)
endif

AGONVEC_DIR ?= ../agonvec
# scorestore brings in scorecodec, scores and decimal.
override AGONVEC_MODULES := audio cli clock config display input mos_env rng scorestore text_resident vdp
ifeq ($(BUILD),development)
override AGONVEC_MODULES += benchmark_csv
endif
include $(AGONVEC_DIR)/mk/agonvec.mk
AGONVEC_OBJS := $(patsubst $(AGONVEC_ROOT)/src/%,$(OBJDIR)/agonvec/%.o,$(basename $(AGONVEC_SOURCES)))

# Override SDK source discovery before it creates link prerequisites. Keep
# the tested link order and never compile benchmark.c for release.
GAME_OBJS := autopilot.o options.o main.o sound.o highscore.o vectorfont.o
ifeq ($(HIT),adl)
GAME_OBJS := hit_adl.o $(GAME_OBJS)
endif
ifeq ($(BUILD),development)
GAME_OBJS += benchmark.o
endif
override OBJS := $(addprefix $(OBJDIR)/,$(GAME_OBJS)) $(AGONVEC_OBJS)

AGONRUNTIME_ADDON_DIR ?= ../agonruntime-addon
include $(shell agondev-config --makefile)
include $(AGONRUNTIME_ADDON_DIR)/runtime.mk
ifneq ($(AGONRUNTIME_ADDON_VERSION),0.1.5)
$(error AGONRUNTIME-ADDON 0.1.5 required)
endif
ifneq ($(shell awk '/^#define AGONVEC_VERSION / {print $$3}' $(AGONVEC_ROOT)/include/agonvec/version.h),"0.1.11")
$(error AGONVEC 0.1.11 required)
endif

$(OBJS): Makefile $(AGONVEC_DIR)/mk/agonvec.mk $(RT_RULES)
OPTIONS_OBJS := $(addprefix $(OBJDIR)/,$(filter options.o main.o benchmark.o,$(GAME_OBJS)))
AV_HEADERS := $(AGONVEC_ROOT)/include/agonvec
$(OPTIONS_OBJS) $(OBJDIR)/highscore.o $(OBJDIR)/vectorfont.o $(OBJDIR)/sound.o $(AGONVEC_OBJS): private CFLAGS += $(AGONVEC_CPPFLAGS)
$(OBJDIR)/main.o $(OBJDIR)/sound.o: include/sound.h
$(OBJDIR)/sound.o $(OBJDIR)/agonvec/audio.o: $(AV_HEADERS)/audio.h $(AV_HEADERS)/vdp.h $(AV_HEADERS)/clock.h
$(OBJDIR)/agonvec/audio.o: $(AGONVEC_ROOT)/src/audio_internal.h $(AGONVEC_ROOT)/src/vdp_internal.h
$(OBJDIR)/agonvec/resident.o $(OBJDIR)/agonvec/resident_io.o: $(AGONVEC_ROOT)/src/resident_internal.h
$(OBJDIR)/agonvec/resident_io.o: $(AGONVEC_ROOT)/src/vdp_internal.h \
  $(addprefix $(AV_HEADERS)/,resident.h plot.h vdp.h clock.h)
$(OBJDIR)/main.o $(OBJDIR)/vectorfont.o: include/vectorfont.h $(AV_HEADERS)/display.h
TEXT_INTERNAL := src/plot_internal.h src/text_internal.h src/vdp_internal.h
$(OBJDIR)/vectorfont.o $(addprefix $(OBJDIR)/agonvec/,$(addsuffix .o,display font plot resident text text_fields text_resident vdp)): \
  $(addprefix $(AV_HEADERS)/,$(addsuffix .h,display font plot resident text text_fields text_resident vdp clock)) \
  $(addprefix $(AGONVEC_ROOT)/,$(TEXT_INTERNAL))
$(OPTIONS_OBJS) $(OBJDIR)/vectorfont.o $(addprefix $(OBJDIR)/agonvec/,$(addsuffix .o,cli config display font text text_fields text_resident)): \
  $(AV_HEADERS)/config.h $(AV_HEADERS)/env.h
$(OBJDIR)/options.o $(OBJDIR)/agonvec/scorecodec.o $(OBJDIR)/agonvec/decimal.o $(OBJDIR)/agonvec/cli.o: $(AV_HEADERS)/decimal.h
$(OBJDIR)/main.o $(OBJDIR)/highscore.o: include/highscore.h $(AV_HEADERS)/scores.h
$(OBJDIR)/agonvec/scores.o: $(AV_HEADERS)/scores.h
$(OBJDIR)/agonvec/scorestore.o $(OBJDIR)/agonvec/scorecodec.o: $(AV_HEADERS)/scores.h \
  $(AV_HEADERS)/scorecodec.h $(AGONVEC_ROOT)/src/scorecodec_internal.h
$(OBJDIR)/highscore.o $(OBJDIR)/agonvec/scorestore.o: $(AV_HEADERS)/scorecodec.h $(AV_HEADERS)/scorestore.h
$(OBJDIR)/options.o $(OBJDIR)/agonvec/cli.o: $(AV_HEADERS)/cli.h
$(OBJDIR)/agonvec/cli.o: $(AV_HEADERS)/version.h
$(OBJDIR)/options.o $(OBJDIR)/agonvec/mos_env.o: $(AV_HEADERS)/mos_env.h $(AV_HEADERS)/env.h
$(OBJDIR)/agonvec/mos_env.o: $(AGONVEC_ROOT)/src/mos_lookup.h
$(OBJDIR)/agonvec/mos_lookup.o: $(INCLUDEDIR)/agon/mos.inc
$(OBJDIR)/agonvec/%.o: $(AGONVEC_ROOT)/src/%.c
	@mkdir -p $(dir $@)
	$(V)$(CC) $(CFLAGS) $< -c -o $@
$(OBJDIR)/agonvec/%.o: $(AGONVEC_ROOT)/src/%.asm
	@mkdir -p $(dir $@)
	$(V)$(ASM) -march=ez80+full -I $(INCLUDEDIR) $< -o $@

$(OBJDIR)/main.o: private CFLAGS += $(HIT_FLAG)
$(OBJDIR)/main.o: include/hit.h $(AV_HEADERS)/input.h $(AV_HEADERS)/mos_input.h
$(OBJDIR)/main.o: $(AV_HEADERS)/rng.h
$(OBJDIR)/main.o $(OBJDIR)/agonvec/clock.o $(OBJDIR)/agonvec/vdp.o: $(AV_HEADERS)/clock.h
$(OBJDIR)/main.o $(OBJDIR)/agonvec/vdp.o: $(AV_HEADERS)/vdp.h
$(OBJDIR)/agonvec/vdp.o: $(AV_HEADERS)/mos_clock.h
$(OPTIONS_OBJS): include/options.h include/autopilot.h include/version.h
$(OBJDIR)/autopilot.o: include/autopilot.h
$(OBJDIR)/main.o: include/geometry_tables.h
ifeq ($(BUILD),development)
CFLAGS += -DAGONOIDS_DEVELOPMENT
$(OPTIONS_OBJS) $(OBJDIR)/agonvec/benchmark.o: $(addprefix $(AV_HEADERS)/,benchmark.h cli.h config.h env.h)
$(OBJDIR)/agonvec/benchmark.o: $(AV_HEADERS)/decimal.h
$(OBJDIR)/main.o $(OBJDIR)/benchmark.o: include/benchmark.h $(AV_HEADERS)/benchmark_run.h $(AV_HEADERS)/mos_env.h
$(OBJDIR)/main.o $(OBJDIR)/benchmark.o $(OBJDIR)/agonvec/benchmark_csv.o: \
  $(addprefix $(AV_HEADERS)/,benchmark_csv.h csv.h csv_wide.h report_meta.h report_platform.h config.h env.h)
$(OBJDIR)/options.o $(OBJDIR)/agonvec/csv.o: $(AV_HEADERS)/csv.h
$(OBJDIR)/agonvec/csv.o: $(AGONVEC_ROOT)/src/csv_mos.h
$(OBJDIR)/agonvec/csv_wide.o $(OBJDIR)/agonvec/csv_ratio.o: \
  $(AV_HEADERS)/csv.h $(AV_HEADERS)/csv_wide.h $(AGONVEC_ROOT)/src/csv_wide.h
$(OBJDIR)/agonvec/report_meta.o: $(AV_HEADERS)/report_meta.h
$(OBJDIR)/agonvec/report_meta.o $(OBJDIR)/agonvec/report_platform.o: \
  $(addprefix $(AV_HEADERS)/,csv.h report_platform.h config.h env.h)
BENCH_OPT := $(lastword $(filter -O%,$(CFLAGS)))
META := $(OBJDIR)/meta
BENCH_FLAGS := -DBENCH_OPT=$(BENCH_OPT) -I$(META)
$(OBJDIR)/benchmark.o: private override CFLAGS += $(BENCH_FLAGS)

# Re-evaluate provenance even after a commit with no source timestamp change.
# Only a changed header invalidates objects (including flag-only changes).
# Report the requested modules in the bounded build_flags field. Hash the
# full dependency closure, including implicit modules, headers and link inputs.
AV_INPUTS := mk/agonvec.mk tools/report_build.py $(patsubst $(AGONVEC_ROOT)/%,%,$(AGONVEC_SOURCES)) \
  src/mos_lookup.h src/csv_mos.h src/csv_wide.h src/scorecodec_internal.h $(TEXT_INTERNAL) \
  src/audio_internal.h src/resident_internal.h \
  $(addprefix include/agonvec/,$(addsuffix .h,$(AGONVEC_SELECTED) env benchmark_run mos_clock mos_input version))
GAME_INPUTS := Makefile scripts/benchmark_build.py $(wildcard include/*.h) \
  $(addprefix src/,$(patsubst %.o,%.c,$(filter-out hit_adl.o,$(GAME_OBJS)))) \
  $(if $(filter hit_adl.o,$(GAME_OBJS)),src/hit_adl.asm)
RT_INPUTS := runtime.mk sources.mk linker.conf src/setflag.asm startup/crt0.src \
  startup/arg_processing.c startup/static_exit.c src/textformat.c src/lib/libc/console_input.h \
  $(RT_SOURCES) $(patsubst $(RT_ROOT)%,%,$(RT_HEADERS))
.PHONY: check-meta benchmark-artifact
$(OBJS): $(META)/report_build.h
$(META)/report_build.h: check-meta
	$(V)python3 -B scripts/benchmark_build.py $(META) $(BINDIR) $(AGONVEC_DIR) $(AGONRUNTIME_ADDON_DIR) \
	  $(CC) $(TARGET) $(HIT) '$(AGONVEC_MODULES)' '$(GAME_INPUTS)' '$(AV_INPUTS)' '$(RT_INPUTS)' \
	  '$(CFLAGS)' '$(AGONVEC_CPPFLAGS)' '$(HIT_FLAG)' '$(BENCH_FLAGS)' '$(ASMFLAGS)' '$(RT_CCFLAGS)' \
	  '$(LINKERFLAGS)$(LINKBINARY) $(OBJS) $(LINKERLIBFLAGS)'
all: benchmark-artifact
benchmark-artifact: $(BINARY)
	$(V)python3 $(AGONVEC_DIR)/tools/report_build.py $(META) --artifact $<
endif

.PHONY: comparison
comparison:
	$(MAKE) -C optimization games
