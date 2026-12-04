/*!************************************************************************************************
  @file NedUtKey.c

  @brief  Ned Key Unit Test

  Copyright 2021 Drew Gislason

  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
  associated documentation files (the "Software"), to deal in the Software without restriction,
  including without limitation the rights to use, copy, modify, merge, publish, distribute,
  sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all copies or
  substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT
  NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
  NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
  DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

*///***********************************************************************************************
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "Ned.h"
#include "NedTest2.h"

/*!------------------------------------------------------------------------------------------------
  show raw key sequences

  @ingroup  ned_test
  @returns  none
*///-----------------------------------------------------------------------------------------------
static void NedTestKeyRaw(void)
{
  flyKey_t    c = 0;
  bool_t      fInNone = 0;

  // get a key, no echo
  printf("Press '.' to exit return for newline, Otherwise, will display raw key sequences\n");
  while(c != '.')
  {
    c = FlyKeyRawGetKey();
    if(c != FLY_KEY_NONE)
    {
      if(c == FLY_KEY_ENTER)
        printf("\r\n");
      printf("%d ",c);
      fflush(stdout);
      fInNone = 0;
    }
    else if(!fInNone)
    {
      fInNone = 1;
      printf("(None) ");
      fflush(stdout);
    }
  }
  printf("\r\n");
  FlyKeyRawDisable();
}

/*-------------------------------------------------------------------------
  Print all the key value/names pairs to stdout in JSON form
-------------------------------------------------------------------------*/
static void NedTestKeyPrintNames(void)
{
  static flyKey_t aKeys[] =
  {
    FLY_KEY_CTRL_SPACE,
    FLY_KEY_CTRL_A,
    FLY_KEY_CTRL_B,
    FLY_KEY_CTRL_C,
    FLY_KEY_CTRL_D,
    FLY_KEY_CTRL_E,
    FLY_KEY_CTRL_F,
    FLY_KEY_CTRL_G,
    FLY_KEY_CTRL_H,
    FLY_KEY_TAB,
    FLY_KEY_CTRL_J,
    FLY_KEY_CTRL_K,
    FLY_KEY_CTRL_L,
    FLY_KEY_ENTER,
    FLY_KEY_CTRL_N,
    FLY_KEY_CTRL_O,
    FLY_KEY_CTRL_P,
    FLY_KEY_CTRL_Q,
    FLY_KEY_CTRL_R,
    FLY_KEY_CTRL_S,
    FLY_KEY_CTRL_T,
    FLY_KEY_CTRL_U,
    FLY_KEY_CTRL_V,
    FLY_KEY_CTRL_W,
    FLY_KEY_CTRL_X,
    FLY_KEY_CTRL_Y,
    FLY_KEY_CTRL_Z,
    FLY_KEY_ESC,
    FLY_KEY_CTRL_BACKSLASH,
    FLY_KEY_CTRL_RIGHT_BRACE,
    FLY_KEY_CTRL_CAROT,
    FLY_KEY_CTRL_MINUS,
    FLY_KEY_BACKSPACE,
    FLY_KEY_UP,
    FLY_KEY_DOWN,
    FLY_KEY_LEFT,
    FLY_KEY_RIGHT,
    FLY_KEY_HOME,
    FLY_KEY_END,
    FLY_KEY_PGUP,
    FLY_KEY_PGDN,
    FLY_KEY_CTRL_UP,
    FLY_KEY_CTRL_DOWN,
    FLY_KEY_CTRL_LEFT,
    FLY_KEY_CTRL_RIGHT,
    FLY_KEY_CTRL_HOME,
    FLY_KEY_CTRL_END,
    FLY_KEY_CTRL_PGUP,
    FLY_KEY_CTRL_PGDN,
    FLY_KEY_ALT_UP,
    FLY_KEY_ALT_DOWN,
    FLY_KEY_ALT_LEFT,
    FLY_KEY_ALT_RIGHT,
    FLY_KEY_ALT_HOME,
    FLY_KEY_ALT_END,
    FLY_KEY_ALT_PGUP,
    FLY_KEY_ALT_PGDN,
    FLY_KEY_FN1,
    FLY_KEY_FN2,
    FLY_KEY_FN3,
    FLY_KEY_FN4,
    FLY_KEY_FN5,
    FLY_KEY_FN6,
    FLY_KEY_FN7,
    FLY_KEY_FN8,
    FLY_KEY_FN9,
    FLY_KEY_FN10,
    FLY_KEY_FN11,
    FLY_KEY_FN12,
    FLY_KEY_ALT_A,
    FLY_KEY_ALT_B,
    FLY_KEY_ALT_C,
    FLY_KEY_ALT_D,
    FLY_KEY_ALT_E,
    FLY_KEY_ALT_F,
    FLY_KEY_ALT_G,
    FLY_KEY_ALT_H,
    FLY_KEY_ALT_I,
    FLY_KEY_ALT_J,
    FLY_KEY_ALT_K,
    FLY_KEY_ALT_L,
    FLY_KEY_ALT_M,
    FLY_KEY_ALT_N,
    FLY_KEY_ALT_O,
    FLY_KEY_ALT_P,
    FLY_KEY_ALT_Q,
    FLY_KEY_ALT_R,
    FLY_KEY_ALT_S,
    FLY_KEY_ALT_T,
    FLY_KEY_ALT_U,
    FLY_KEY_ALT_V,
    FLY_KEY_ALT_W,
    FLY_KEY_ALT_X,
    FLY_KEY_ALT_Y,
    FLY_KEY_ALT_Z,
    FLY_KEY_BACK_TAB,
    FLY_KEY_DELETE,
    FLY_KEY_ALT_DASH,
    FLY_KEY_ALT_EQUAL,
    FLY_KEY_ALT_LEFT_BRACE,
    FLY_KEY_ALT_RIGHT_BRACE,
    FLY_KEY_ALT_BACKSLASH,
    FLY_KEY_ALT_SPACE,
    FLY_KEY_ALT_COLON,
    FLY_KEY_ALT_QUOTE,
    FLY_KEY_ALT_COMMA,
    FLY_KEY_ALT_PERIOD,
    FLY_KEY_ALT_SLASH,
    FLY_KEY_NONE
  };
  const char *szName;

  printf("{\r\n  \"nedKeys\": {\r\n");
  for(unsigned i=0; i<NumElements(aKeys); ++i)
  {
    szName = FlyKeyName(aKeys[i]);
    if( strcmp(szName,"Ctrl-\\") == 0 )
      szName = "Ctrl-\\\\";
    if( strcmp(szName,"Alt-\\") == 0 )
      szName = "Alt-\\\\";
    if( strcmp(szName,"Alt-\"") == 0 )
      szName = "Alt-\\\"";

    printf("    \"%s\": %d", szName, aKeys[i]);
    if(i + 1 != NumElements(aKeys))
      printf(",");
    printf("\r\n");
  }
  printf("  }\r\n}\r\n");
}

/*!------------------------------------------------------------------------------------------------
  Test Case testing key names

  @ingroup    ned_test
  @returns    none
*///-----------------------------------------------------------------------------------------------
void TcCheckKeyNames(void)
{
  static char * aszNames[] =
  {
    "Ctrl-Space",
    "Ctrl-A",
    "Ctrl-B",
    "Ctrl-C",
    "Ctrl-D",
    "Ctrl-E",
    "Ctrl-F",
    "Ctrl-G",
    "Ctrl-H",
    "Tab",
    "Ctrl-J",
    "Ctrl-K",
    "Ctrl-L",
    "Enter",
    "Ctrl-N",
    "Ctrl-O",
    "Ctrl-P",
    "Ctrl-Q",
    "Ctrl-R",
    "Ctrl-S",
    "Ctrl-T",
    "Ctrl-U",
    "Ctrl-V",
    "Ctrl-W",
    "Ctrl-X",
    "Ctrl-Y",
    "Ctrl-Z",
    "Esc",
    "Ctrl-\\",
    "Ctrl-]",
    "Ctrl-^",
    "Ctrl--",
    " ",
    "a",
    "~",
    "Backspace",
    "Up",
    "Down",
    "Left",
    "Right",
    "Home",
    "End",
    "PgUp",
    "PgDn",
    "Ctrl-Up",
    "Ctrl-Down",
    "Ctrl-Left",
    "Ctrl-Right",
    "Ctrl-Home",
    "Ctrl-End",
    "Ctrl-PgUp",
    "Ctrl-PgDn",
    "Alt-Up",
    "Alt-Down",
    "Alt-Left",
    "Alt-Right",
    "Alt-Home",
    "Alt-End",
    "Alt-PgUp",
    "Alt-PgDn",
    "Shift-Left",
    "Shift-Right",
    "Ctrl-Backspace",
    "Fn1",
    "Fn2",
    "Fn3",
    "Fn4",
    "Fn5",
    "Fn6",
    "Fn7",
    "Fn8",
    "Fn9",
    "Fn10",
    "Fn11",
    "Fn12",
    "Alt-A",
    "Alt-B",
    "Alt-C",
    "Alt-D",
    "Alt-E",
    "Alt-F",
    "Alt-G",
    "Alt-H",
    "Alt-I",
    "Alt-J",
    "Alt-K",
    "Alt-L",
    "Alt-M",
    "Alt-N",
    "Alt-O",
    "Alt-P",
    "Alt-Q",
    "Alt-R",
    "Alt-S",
    "Alt-T",
    "Alt-U",
    "Alt-V",
    "Alt-W",
    "Alt-X",
    "Alt-Y",
    "Alt-Z",
    "Backtab",
    "Delete",
    "Alt--",
    "Alt-=",
    "Alt-[",
    "Alt-]",
    "Alt-\\",
    "Alt-Space",
    "Alt-;",
    "Alt-'",
    "Alt-,",
    "Alt-.",
    "Alt-/",
    "None",
    "Blah"
  };
  unsigned    i;
  flyKey_t    key;
  unsigned    cols = 4;

  NedTestBegin();

  printf("\n");
  for(i=0; i<NumElements(aszNames); ++i)
  {
    if(i && ((i % cols) == 0))
      printf("\n");
    printf("%*s = key %3u  ", 14, aszNames[i], FlyKeyFromName(aszNames[i]));
  }
  printf("\n");

  printf("\n%lu Keys. Examine names and keys above. Press 'p' for pass, 'f' for fail: ", NumElements(aszNames)-1);
  fflush(stdout);

  while(1)
  {
    key = FlyKeyGetKey();
    if(key == 'p')
      break;
    else if(key == 'f')
      NedTestFailed();
  }

  NedTestEnd();

  FlyKeyRawDisable();
  printf("%c\r\n", key);
}

static bool_t fInIdle = FALSE;
bool_t NtkIdle(void *pData)
{
  (void)pData;
  if(!fInIdle)
  {
    fInIdle = TRUE;
    printf("idle\n");
  }
  return FALSE;   // keep waiting for a real key
}

/*!------------------------------------------------------------------------------------------------
  Test Case testing keyboard input

  @ingroup    ned_test
  @returns    none
*///-----------------------------------------------------------------------------------------------
void TcKeys(void)
{
  flyKey_t    key;

  NedTestBegin();

  FlyKeySetIdle(NtkIdle, NULL);
  printf("\n\nTry various keys. When done, press 'p' for pass, 'f' for fail\n");
  while(1)
  {
    key = FlyKeyGetKey();
    fInIdle = FALSE;
    printf("%d - %s\n", key, FlyKeyName(key));
    if(key == 'p')
      break;
    else if(key == 'f')
      NedTestFailed();
  }

  NedTestEnd();
  FlyKeyRawDisable();
}

int main(int argc, char *argv[])
{
  const sTestCase_t   aTestCases[] =
  { 
    { "TcKeys",           TcKeys,           TC_USER_INPUT },
    { "TcCheckKeyNames",  TcCheckKeyNames,  TC_USER_INPUT }
  };
  hTestSuite_t        hSuite;
  int                 ret;
  int                 i;
  bool_t              fRaw   = FALSE;
  bool_t              fNames = FALSE;

  for(i=1; i<argc; ++i)
  {
    if(strcmp(argv[i], "--help") == 0)
    {
      printf("test_flykey [-raw] [-names]\n");
      exit(1);
    }
    if(strcmp(argv[i], "-raw") == 0)
      fRaw = TRUE;
    else if(strcmp(argv[i], "-names") == 0)
      fNames = TRUE;
  }
  NedTestInit(argc, argv);

  if(fRaw)
  {
    NedTestKeyRaw();
    exit(0);
  }
  else if(fNames)
  {
    NedTestKeyPrintNames();
    exit(0);
  }

  hSuite = NedTestNew("NedTestKey", NumElements(aTestCases), aTestCases);

  NedTestRun(hSuite);

  ret = NedTestSummary(hSuite);
  NedTestFree(hSuite);

  return ret;
}
