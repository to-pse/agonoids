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
# cli selects decimal, also used directly by options and highscores.
override AGONVEC_MODULES := cli config mos_env
ifeq ($(BUILD),development)
override AGONVEC_MODULES += benchmark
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

$(OBJS): Makefile
OPTIONS_OBJS := $(addprefix $(OBJDIR)/,$(filter options.o main.o benchmark.o,$(GAME_OBJS)))
AV_HEADERS := $(AGONVEC_ROOT)/include/agonvec
$(OPTIONS_OBJS) $(OBJDIR)/highscore.o $(AGONVEC_OBJS): CFLAGS += $(AGONVEC_CPPFLAGS)
$(OPTIONS_OBJS) $(OBJDIR)/agonvec/cli.o $(OBJDIR)/agonvec/config.o: $(AV_HEADERS)/config.h $(AV_HEADERS)/env.h
$(OBJDIR)/options.o $(OBJDIR)/highscore.o $(OBJDIR)/agonvec/decimal.o $(OBJDIR)/agonvec/cli.o: $(AV_HEADERS)/decimal.h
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

$(OBJDIR)/main.o: CFLAGS += $(HIT_FLAG)
$(OBJDIR)/main.o: include/hit.h
$(OPTIONS_OBJS): include/options.h include/autopilot.h include/version.h
ifeq ($(BUILD),development)
CFLAGS += -DAGONOIDS_DEVELOPMENT
$(OPTIONS_OBJS) $(OBJDIR)/agonvec/benchmark.o: $(addprefix $(AV_HEADERS)/,benchmark.h cli.h config.h env.h)
$(OBJDIR)/agonvec/benchmark.o: $(AV_HEADERS)/decimal.h
$(OBJDIR)/main.o $(OBJDIR)/benchmark.o: $(AV_HEADERS)/benchmark_run.h
$(OBJDIR)/main.o $(OBJDIR)/benchmark.o: include/benchmark.h
BENCH_OPT := $(lastword $(filter -O%,$(CFLAGS)))
$(OBJDIR)/benchmark.o: override CFLAGS += -DBENCH_OPT=\"$(BENCH_OPT)\"
endif

.PHONY: comparison
comparison:
	$(MAKE) -C optimization games
