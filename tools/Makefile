#  Ned Makefile for Tools
#  Copyright (c) 2021 Who What Ware, All Rights Reserved.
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
INCLUDE=-I. -I ../src -I$(FLYLIBC)/inc

.PHONY: clean 

all: file2c sizes termcolors

clean:
	rm -f file2c
	rm -f sizes
	rm -f termcolors
	rm -f sysname
	rm -f *.o

file2c: file2c.c
	$(CC) $< $(CFLAGS) $@

sizes: sizes.c
	$(CC) $< $(CFLAGS) $@

termcolors: termcolors.c FlyAnsi.o
	$(CC) $(INCLUDE) FlyAnsi.o $< $(CFLAGS) $@

FlyAnsi.o: $(FLYLIBC)/lib/FlyAnsi.c
	$(CC) -c $(INCLUDE) $< $(CFLAGS) FlyAnsi.o
