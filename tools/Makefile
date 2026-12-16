#  Ned Makefile for Tools
#  Copyright (c) 2026 Who What Ware, All Rights Reserved.
#

UNAME=$(shell uname -s)

ifdef WINDIR
	HOSTENV=Cygwin
else
	ifeq ($(UNAME),Darwin)
		HOSTENV=Mac
	else
		HOSTENV=Linux
	endif
endif

# defines
CC ?= gcc
CFLAGS = -Wall -Werror -o
FLYLIBC ?= ../../flylibc
INCLUDE=-I. -I../inc -I$(FLYLIBC)/inc

.PHONY: clean nedmap

all: file2c nedmap sizes termcolors

clean:
	rm -f file2c
	rm -f sizes
	rm -f termcolors
	rm -f sysname
	rm -f *.o
	rm -f nedmap

file2c: file2c.c
	$(CC) $< $(CFLAGS) $@

sizes: sizes.c
	$(CC) $< $(CFLAGS) $@

termcolors: termcolors.c FlyAnsi.o
	$(CC) $(INCLUDE) FlyAnsi.o $< $(CFLAGS) $@

FlyAnsi.o: $(FLYLIBC)/lib/FlyAnsi.c
	$(CC) -c $(INCLUDE) $< $(CFLAGS) FlyAnsi.o

# nedmap reads src/NedKeyMap.c and src/NedCmd.c and prints the Markdown tables for
# docs/NedManual.md 2.7 (-k) and 5.1 (-c). Not part of "all".
nedmap: nedmap.c $(FLYLIBC)/lib/FlyKey.c $(FLYLIBC)/lib/FlySignal.c
	$(CC) $(INCLUDE) nedmap.c $(FLYLIBC)/lib/FlyKey.c $(FLYLIBC)/lib/FlySignal.c $(CFLAGS) $@
