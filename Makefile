# ------------------------------------------------
# Generic Makefile
#
# Author: yanick.rochon@gmail.com
# Date  : 2011-08-10
#
# Changelog :
#   2010-11-05 - first version
#   2011-08-10 - added structure : sources, objects, binaries
#                thanks to http://stackoverflow.com/users/128940/beta
#   2017-04-24 - changed order of linker params
# ------------------------------------------------

# $< is first prerequisite
# $@ is the current target

# project name (generate executable with this name)
NAME := ascii_renderer

CC       = g++ 
# compiling flags here
CFLAGS   = -O3 -std=c++26 -Wall -Wextra -Wfloat-equal -Wundef -Wshadow=compatible-local -Wpointer-arith -Winit-self

DEBUG_CFLAGS = -ggdb -DDEBUG
# -fsanitize=address -fsanitize=undefined
# -fsanitize=thread

LINKER   = g++ 
# linking flags here
LFLAGS   = -Wall -lraylib -limgui 

# change these to proper directories where each file should be
SRCDIR   = src
BINDIR   = build/release
DBGDIR = build/debug


TESTS    = $(filter $(SRCDIR)/test*.cpp, $(wildcard $(SRCDIR)/*.cpp))
SOURCES  = $(filter-out $(SRCDIR)/test*.cpp, $(wildcard $(SRCDIR)/*.cpp))
INCLUDES = $(wildcard $(SRCDIR)/*.h)
OBJECTS  = $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SOURCES))
rm       = rm -f

.PHONY: debug
.PHONY: build
.PHONY: test
.PHONY: clean

build: OBJDIR  = $(BINDIR)/obj

.SECONDEXPANSION:
debug: CFLAGS += $(DEBUG_CFLAGS)
debug: LFLAGS += $(DEBUG_LFLAGS)
debug: BINDIR  = $(DBGDIR)
debug: OBJDIR  = $(DBGDIR)/obj

debug: $(DBGDIR)/$(NAME)
build: $(BINDIR)/$(NAME)

$(BINDIR)/$(NAME) : $$(OBJECTS)
	@mkdir -p $(@D)
	@$(LINKER) $(OBJECTS) $(LFLAGS) -o $@
	@echo "Linking complete!"

$(DBGDIR)/$(NAME) : $$(OBJECTS)
	@mkdir -p $(@D)
	$(LINKER) $(OBJECTS) $(LFLAGS) -o $@
	@echo "Linking complete!"

# '::' means final rule (sources can't be targets)
$(DBGDIR)/obj/%.o :: $(SRCDIR)/%.cpp
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) -c -o $@ $<
	@echo "Compiled "$@" successfully!"

$(BINDIR)/obj/%.o :: $(SRCDIR)/%.cpp
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) -c -o $@ $<
	@echo "Compiled "$@" successfully!"

test: $(SRCDIR)/test.cpp

clean:
	@$(rm) $(OBJECTS)
	@echo "Cleanup complete!"

.PHONY: remove
remove: clean
	@$(rm) $(DBGDIR)/$(NAME)
	@$(rm) $(BINDIR)/$(NAME)
	@echo "Executable removed!"
