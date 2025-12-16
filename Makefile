# SPDX-License-Identifier: MIT
# Author:  Giovanni Santini
# Mail:    giovanni.santini@proton.me
# License: MIT

#
# Compiler flags
#
CFLAGS        = -Wall -Werror -Wextra -Wpedantic -std=c99
DEBUG_FLAGS   = -ggdb
RELEASE_FLAGS = -DCOMMIT_HASH=$(shell git rev-parse --verify HEAD)
LDFLAGS       = -lm
CC?           = gcc

#
# Project files
#
OUT_NAME = micro-audio
OBJ      = micro-audio.o

#
# Commands
#
all: $(OUT_NAME)

debug: CFLAGS += $(DEBUG_FLAGS)
debug: $(OUT_NAME)

release: CFLAGS += $(RELEASE_FLAGS) 
release: $(OUT_NAME)

run: $(OUT_NAME)
	chmod +x $(OUT_NAME)
	./$(OUT_NAME)

clean:
	rm -f $(OBJ)

distclean:
	rm -f $(OUT_NAME)

$(OUT_NAME): $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) $(CFLAGS) -o $(OUT_NAME)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
