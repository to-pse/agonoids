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
override AGONVEC_MODULES := cli
include $(AGONVEC_DIR)/mk/agonvec.mk
AGONVEC_OBJS := $(patsubst $(AGONVEC_ROOT)/src/%.c,$(OBJDIR)/agonvec/%.o,$(AGONVEC_SOURCES))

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
$(OBJDIR)/options.o $(OBJDIR)/highscore.o $(AGONVEC_OBJS): CFLAGS += $(AGONVEC_CPPFLAGS)
$(OBJDIR)/options.o $(OBJDIR)/highscore.o $(AGONVEC_OBJS): $(AGONVEC_ROOT)/include/agonvec/decimal.h
$(OBJDIR)/options.o $(OBJDIR)/agonvec/cli.o: $(addprefix $(AGONVEC_ROOT)/include/agonvec/,cli.h config.h env.h)
$(OBJDIR)/agonvec/cli.o: $(AGONVEC_ROOT)/include/agonvec/version.h
$(OBJDIR)/agonvec/%.o: $(AGONVEC_ROOT)/src/%.c
	@mkdir -p $(dir $@)
	$(V)$(CC) $(CFLAGS) $< -c -o $@

$(OBJDIR)/main.o: CFLAGS += $(HIT_FLAG)
$(OBJDIR)/main.o: include/hit.h
$(OBJDIR)/main.o $(OBJDIR)/options.o: include/options.h include/autopilot.h include/version.h
ifeq ($(BUILD),development)
CFLAGS += -DAGONOIDS_DEVELOPMENT
$(OBJDIR)/main.o $(OBJDIR)/benchmark.o: include/benchmark.h
$(OBJDIR)/benchmark.o: include/options.h include/autopilot.h include/version.h
BENCH_OPT := $(lastword $(filter -O%,$(CFLAGS)))
$(OBJDIR)/benchmark.o: override CFLAGS += -DBENCH_OPT=\"$(BENCH_OPT)\"
endif

.PHONY: comparison
comparison:
	$(MAKE) -C optimization games
