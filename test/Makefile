#  Ned Makefile for Test Suite
#  Copyright (c) 2021 Drew Gislason, All Rights Reserved.
#

UNAME=$(shell uname -s)

ifdef WINDIR
	HOSTENV=Cygwin
	HOSTFLAGS=-g
	HOST_LFLAGS=-limagehlp
else
	ifeq ($(UNAME),Darwin)
		HOSTENV=Mac
		HOSTFLAGS=-g
		HOST_LFLAGS=-g
	else
		HOSTENV=Linux
		HOSTFLAGS=-g
		HOST_LFLAGS= 
	endif
endif

# common dependancies
DEPS=../inc/Ned.h

# output folder
OUT=out

# defines

CC ?= gcc
FLYLIBC ?= ../../flylibc
INCLUDE=-I. -I../inc -I ../src -I$(FLYLIBC)/inc
DEFINES=-DNEDDBG_LEVEL=1 -DDEBUG=1
CCFLAGS=-Wall -Werror $(HOSTFLAGS) $(INCLUDE) -o
CFLAGS=-c $(DEFINES) $(CCFLAGS)
LFLAGS=$(HOST_LFLAGS) -o

$(OUT)/%.o: ../src/%.c $(DEPS)
	$(CC) $< $(CFLAGS) $@

OBJS_TEST2_BASE = \
	$(OUT)/FlyAnsi.o \
	$(OUT)/FlySignal.o \
	$(OUT)/NedTestAssert.o \
	$(OUT)/NedLog.o \
	$(OUT)/NedUtilFile.o \
	$(OUT)/NedUtilStr.o \
	$(OUT)/NedTest2.o

OBJ_TEST_NEDALL = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedTestAll.o

OBJ_TEST_NEDANSI = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/FlyKey.o \
	$(OUT)/NedTestAnsi.o

OBJS_TEST_NEDBUF = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedTestBuffer.o

OBJS_TEST_NEDCMD = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedCmd.o \
	$(OUT)/NedTestCmdEmpty.o \
	$(OUT)/NedTestCmd.o

OBJ_TEST_NEDFILE = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedFile.o \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedPoint.o \
	$(OUT)/NedPointEdit.o \
	$(OUT)/NedPointMisc.o \
	$(OUT)/NedTestFile.o

OBJS_TEST_NEDJSON = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedJson.o \
	$(OUT)/NedTestJson.o

OBJS_TEST_NEDJSON2 = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedJson2.o \
	$(OUT)/NedTestJson2.o

OBJ_TEST_NEDKEY = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/FlyKey.o \
	$(OUT)/NedTestKey.o

OBJ_TEST_NEDKEYMAP = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedCmd.o \
	$(OUT)/FlyKey.o \
	$(OUT)/NedKeyMap.o \
	$(OUT)/NedMenu.o \
	$(OUT)/NedWin.o \
	$(OUT)/NedTheme.o \
	$(OUT)/NedTestCmdEmpty.o \
	$(OUT)/NedTestKeyMap.o

OBJS_TEST_NEDLANG = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedLanguage.o \
	$(OUT)/NedTestLang.o

OBJS_TEST_NEDLIST = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedList.o \
	$(OUT)/NedTestList.o

OBJ_TEST_NEDLOG = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedTestLog.o

OBJ_TEST_NEDMEM = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedMem.o \
	$(OUT)/NedTestMem.o

OBJ_TEST_NEDMENU = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedCmd.o \
	$(OUT)/FlyKey.o \
	$(OUT)/NedKeyMap.o \
	$(OUT)/NedMenu.o \
	$(OUT)/NedTestCmdEmpty.o \
	$(OUT)/NedTheme.o \
	$(OUT)/NedWin.o \
	$(OUT)/NedTestMenu.o

OBJ_TEST_NEDMSG = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedWin.o \
	$(OUT)/FlyKey.o \
	$(OUT)/NedKeyMap.o \
	$(OUT)/NedTheme.o \
	$(OUT)/NedTestCmdEmpty.o \
	$(OUT)/NedMsg.o \
	$(OUT)/NedTestMsg.o

OBJ_TEST_NEDPOINT = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedPoint.o \
	$(OUT)/NedPointClip.o \
	$(OUT)/NedPointEdit.o \
	$(OUT)/NedPointMisc.o \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedTestPoint.o

OBJS_TEST_NEDPOSLIST = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedFile.o \
	$(OUT)/NedList.o \
	$(OUT)/NedPoint.o \
	$(OUT)/NedPointEdit.o \
	$(OUT)/NedPointMisc.o \
	$(OUT)/NedPosList.o \
	$(OUT)/NedTestPosList.o

OBJ_TEST_NEDSETTINGS = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedCmd.o \
	$(OUT)/NedJson2.o \
	$(OUT)/FlyKey.o \
	$(OUT)/NedKeyMap.o \
	$(OUT)/NedLanguage.o \
	$(OUT)/NedList.o \
	$(OUT)/NedFile.o \
	$(OUT)/NedPoint.o \
	$(OUT)/NedPointEdit.o \
	$(OUT)/NedPointMisc.o \
	$(OUT)/NedPosList.o \
	$(OUT)/NedSettings.o \
	$(OUT)/NedTheme.o \
	$(OUT)/NedTestCmdEmpty.o \
	$(OUT)/NedTestSettings.o

OBJS_TEST_NEDSIG = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedTestSig.o

OBJ_TEST_SIMPLE = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedTestSimple.o

OBJ_TEST_NEDTHEME = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/FlyKey.o \
	$(OUT)/NedTheme.o \
	$(OUT)/NedTestTheme.o

OBJ_TEST_NEDUNDO = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedFile.o \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedPoint.o \
	$(OUT)/NedPointEdit.o \
	$(OUT)/NedPointMisc.o \
	$(OUT)/NedUndo.o \
	$(OUT)/NedTestUndo.o

OBJ_TEST_NEDUTILS = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedTestUtils.o

OBJ_TEST_NEDVIEW = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/NedBuffer.o \
	$(OUT)/NedCmd.o \
	$(OUT)/NedFile.o \
	$(OUT)/FlyKey.o \
	$(OUT)/NedKeyMap.o \
	$(OUT)/NedLanguage.o \
	$(OUT)/NedMsg.o \
	$(OUT)/NedPoint.o \
	$(OUT)/NedPointEdit.o \
	$(OUT)/NedPointMisc.o \
	$(OUT)/NedTestCmdEmpty.o \
	$(OUT)/NedTheme.o \
	$(OUT)/NedView.o \
	$(OUT)/NedWin.o \
	$(OUT)/NedTestView.o

OBJ_TEST_NEDWIN = \
	$(OBJS_TEST2_BASE) \
	$(OUT)/FlyKey.o \
	$(OUT)/NedWin.o \
	$(OUT)/NedTestWin.o


HELLO_WIN = hello_win.c $(FLYLIBC)/lib/FlyAssert.c $(FLYLIBC)/lib/FlyAnsi.c ../src/NedWin.c

HELLO_JSON = hello_json.c ../src/NedJson.c

.PHONY: clean mkout SayAll

all: SayAll ../src/NedManual.h test_simple test_all test_ansi test_buffer test_cmd test_file \
	test_json2 test_key test_keymap test_lang test_list test_log test_mem test_menu \
	test_msg test_point test_poslist test_theme test_settings test_sig test_undo test_utils \
	test_view test_win SayDone

SayAll:
	@echo ------------------------------
	@echo Making ned test suite...
	@echo ------------------------------

SayDone:
	@echo ------------------------------
	@echo Created test suite: test_*
	@echo ------------------------------

test_simple: mkout $(OBJ_TEST_SIMPLE)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_SIMPLE)
	@echo Linked $@ ...

hello_json: $(HELLO_JSON)
	$(CC) $(CCFLAGS) $@ $(HELLO_JSON)
	@echo Linked $@ ...

hello_win: $(HELLO_WIN)
	$(CC) $(CCFLAGS) $@ $(HELLO_WIN)
	@echo Linked $@ ...

test_all: mkout $(OBJ_TEST_NEDALL)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDALL)
	@echo Linked $@ ...

test_ansi: mkout $(OBJ_TEST_NEDANSI)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDANSI)
	@echo Linked $@ ...

test_buffer: mkout $(OBJS_TEST_NEDBUF)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDBUF)
	@echo Linked $@ ...

test_cmd: mkout $(OBJS_TEST_NEDCMD)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDCMD)
	@echo Linked $@ ...

test_file: mkout $(OBJ_TEST_NEDFILE)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDFILE)
	@echo Linked $@ ...

test_json2: mkout $(OBJS_TEST_NEDJSON2)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDJSON2)
	@echo Linked $@ ...

test_lang: mkout $(OBJS_TEST_NEDLANG)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDLANG)
	@echo Linked $@ ...

test_list: mkout $(OBJS_TEST_NEDLIST)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDLIST)
	@echo Linked $@ ...

test_key: mkout $(OBJ_TEST_NEDKEY)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDKEY)
	@echo Linked $@ ...

test_keymap: mkout $(OBJ_TEST_NEDKEYMAP)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDKEYMAP)
	@echo Linked $@ ...

test_log: mkout $(OBJ_TEST_NEDLOG)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDLOG)
	@echo Linked $@ ...

test_mem: mkout $(OBJ_TEST_NEDMEM)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDMEM)
	@echo Linked $@ ...

test_menu: mkout $(OBJ_TEST_NEDMENU)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDMENU)
	@echo Linked $@ ...

test_msg: mkout $(OBJ_TEST_NEDMSG)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDMSG)
	@echo Linked $@ ...

test_point: mkout $(OBJ_TEST_NEDPOINT)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDPOINT)
	@echo Linked $@ ...

test_poslist: mkout $(OBJS_TEST_NEDPOSLIST)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDPOSLIST)
	@echo Linked $@ ...

test_settings: mkout $(OBJ_TEST_NEDSETTINGS)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDSETTINGS)
	@echo Linked $@ ...

test_sig: mkout $(OBJS_TEST_NEDSIG)
	$(CC) $(LFLAGS) $@ $(OBJS_TEST_NEDSIG)
	@echo Linked $@ ...

test_theme: mkout $(OBJ_TEST_NEDTHEME)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDTHEME)
	@echo Linked $@ ...

test_undo: mkout $(OBJ_TEST_NEDUNDO)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDUNDO)
	@echo Linked $@ ...

test_utils: mkout $(OBJ_TEST_NEDUTILS)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDUTILS)
	@echo Linked $@ ...

test_view: mkout $(OBJ_TEST_NEDVIEW)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDVIEW)
	@echo Linked $@ ...

test_win: mkout $(OBJ_TEST_NEDWIN)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_NEDWIN)
	@echo Linked $@ ...

# clean up files that don't need to be checked in to git
# "test_*" are test case executables, "tmpdata_*" are temporary test case data
clean:
	rm -rf out/
	rm -f *.log
	rm -f test_*
	rm -f tmp*
	rm -f json_hello
	rm -f win_example

# make the out folder
mkout:
	-if test ! -d $(OUT); then mkdir $(OUT); fi

$(OUT)/FlyAnsi.o: $(FLYLIBC)/lib/FlyAnsi.c $(FLYLIBC)/inc/FlyAnsi.h $(FLYLIBC)/inc/Fly.h
	$(CC) $< $(CFLAGS) $@

$(OUT)/FlySignal.o: $(FLYLIBC)/lib/FlySignal.c $(FLYLIBC)/inc/FlySignal.h $(FLYLIBC)/inc/Fly.h
	$(CC) $< $(CFLAGS) $@

$(OUT)/FlyKey.o: $(FLYLIBC)/lib/FlyKey.c $(FLYLIBC)/inc/FlyKey.h $(FLYLIBC)/inc/FlySignal.h $(FLYLIBC)/inc/Fly.h
	$(CC) $< $(CFLAGS) $@

# Local files to compile
$(OUT)/NedTest2.o: NedTest2.c NedTest2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestAll.o: NedTestAll.c NedTest2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestAnsi.o: NedTestAnsi.c NedTest2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestAssert.o: NedTestAssert.c NedTest2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestBuffer.o: NedTestBuffer.c ../inc/NedBuffer.h $(DEPS)
	$(CC) -DUNIT_TEST=1 $(CFLAGS) $@ $<

$(OUT)/NedTestCmd.o: NedTestCmd.c ../inc/NedCmd.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestCmdEmpty.o: NedTestCmdEmpty.c $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestFile.o: NedTestFile.c ../inc/NedFile.h $(DEPS)
	$(CC) -DUNIT_TEST=1 $(CFLAGS) $@ $<

$(OUT)/NedTestJson2.o: NedTestJson2.c ../inc/NedJson2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestKey.o: NedTestKey.c NedTest2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestKeyMap.o: NedTestKeyMap.c ../inc/NedKeyMap.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestLang.o: NedTestLang.c ../inc/NedLanguage.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestList.o: NedTestList.c ../inc/NedList.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestLog.o: NedTestLog.c ../inc/NedLog.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestMem.o: NedTestMem.c ../inc/NedMem.h $(DEPS)
	$(CC) -DUNIT_TEST=1 $(CFLAGS) $@ $<

$(OUT)/NedTestMenu.o: NedTestMenu.c ../inc/NedMenu.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestMsg.o: NedTestMsg.c ../inc/NedMsg.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestPoint.o: NedTestPoint.c ../inc/NedPoint.h $(DEPS)
	$(CC) -DUNIT_TEST=1 $(CFLAGS) $@ $<

$(OUT)/NedTestPosList.o: NedTestPosList.c ../inc/NedPosList.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestSettings.o: NedTestSettings.c ../inc/NedEditor.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestSig.o: NedTestSig.c NedTest2.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestSimple.o: NedTestSimple.c $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestTheme.o: NedTestTheme.c ../inc/NedTheme.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestView.o: NedTestView.c ../inc/NedView.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestUndo.o: NedTestUndo.c ../inc/NedUndo.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestUtils.o: NedTestUtils.c ../inc/NedUtilFile.h ../inc/NedUtilStr.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/NedTestWin.o: NedTestWin.c ../inc/NedWin.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/json_hello.o: json_hello.c ../inc/NedJson.h $(DEPS)
	$(CC) -DUNIT_TEST=1 $(CFLAGS) $@ $<

../src/NedManual.h: ../docs/NedManual.md
	../tools/file2c ../docs/NedManual.md ../src/NedManual.h gszNedManual
