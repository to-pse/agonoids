# Copyright (C) 2026 Tobias Erichsen
# SPDX-License-Identifier: GPL-3.0-or-later

NAME=agonoids
LDHAS_ARG_PROCESSING=1
LDHAS_EXIT_HANDLER=1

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
ifeq ($(origin OBJDIR),undefined)
override OBJDIR := obj/$(HIT)
endif
endif

AGONRUNTIME_ADDON_DIR ?= ../agonruntime-addon
include $(shell agondev-config --makefile)
include $(AGONRUNTIME_ADDON_DIR)/runtime.mk

# Preserve the baseline link order across filesystems (AgonDev uses find).
LINK_ORDER := $(addprefix $(OBJDIR)/,hit_adl.o autopilot.o \
              options.o main.o sound.o highscore.o vectorfont.o)
OBJS := $(filter $(OBJS),$(LINK_ORDER)) $(sort $(filter-out $(LINK_ORDER),$(OBJS)))
ifneq ($(HIT),adl)
OBJS := $(filter-out $(OBJDIR)/hit_adl.o,$(OBJS))
$(OBJDIR)/main.o: CFLAGS += $(HIT_FLAG)
endif

# The SDK scans only src/ and has already expanded the link prerequisites.
AGONVEC_DIR ?= ../agonvec
override AGONVEC_MODULES := decimal
include $(AGONVEC_DIR)/mk/agonvec.mk
AGONVEC_OBJS := $(patsubst $(AGONVEC_ROOT)/src/%.c,$(OBJDIR)/agonvec/%.o,$(AGONVEC_SOURCES))
OBJS += $(AGONVEC_OBJS)
$(LINKBINARY): $(AGONVEC_OBJS)
$(AGONVEC_OBJS): $(RT_HEADERS)
$(OBJDIR)/highscore.o $(AGONVEC_OBJS): CFLAGS += $(AGONVEC_CPPFLAGS)
$(OBJDIR)/highscore.o $(AGONVEC_OBJS): $(AGONVEC_ROOT)/include/agonvec/decimal.h
$(OBJDIR)/agonvec/%.o: $(AGONVEC_ROOT)/src/%.c
	@mkdir -p $(dir $@)
	$(V)$(CC) $(CFLAGS) $< -c -o $@

$(OBJDIR)/main.o $(OBJDIR)/options.o $(OBJDIR)/benchmark.o: include/options.h include/autopilot.h include/version.h Makefile
$(OBJDIR)/main.o: include/hit.h include/benchmark.h
$(OBJDIR)/benchmark.o: include/benchmark.h
BENCH_OPT := $(lastword $(filter -O%,$(CFLAGS)))
$(OBJDIR)/benchmark.o: override CFLAGS += -DBENCH_OPT=\"$(BENCH_OPT)\"

.PHONY: comparison
comparison:
	$(MAKE) -C optimization games
