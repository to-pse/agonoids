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

include $(shell agondev-config --makefile)

# Preserve the baseline link order across filesystems (AgonDev uses find).
LINK_ORDER := $(addprefix $(OBJDIR)/,setflag.o hit_adl.o autopilot.o textformat.o \
              options.o main.o sound.o highscore.o vectorfont.o)
OBJS := $(filter $(OBJS),$(LINK_ORDER)) $(sort $(filter-out $(LINK_ORDER),$(OBJS)))
ifneq ($(HIT),adl)
OBJS := $(filter-out $(OBJDIR)/hit_adl.o,$(OBJS))
$(OBJDIR)/main.o: CFLAGS += $(HIT_FLAG)
endif
$(OBJDIR)/main.o $(OBJDIR)/options.o $(OBJDIR)/benchmark.o: include/options.h include/autopilot.h include/version.h Makefile
$(OBJDIR)/main.o: include/hit.h include/benchmark.h
$(OBJDIR)/benchmark.o: include/benchmark.h include/textformat.h
BENCH_OPT := $(lastword $(filter -O%,$(CFLAGS)))
$(OBJDIR)/benchmark.o: override CFLAGS += -DBENCH_OPT=\"$(BENCH_OPT)\"

.PHONY: comparison
comparison:
	$(MAKE) -C optimization games
