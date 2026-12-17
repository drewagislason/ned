/*!************************************************************************************************
  @file NedKeyMap.c

  @brief  Default/Factory Key and Menu Map Implementation

  This module maps both keys and menus. It maps keys to commands. It maps menu items to keys and
  commands. It has a set of functions to set up alternate key/commmand pairs as well.

  Knows nothing about the vlue. Pure model

  @copyright Copyright (c) 2026 Drew Gislason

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
#include "Ned.h"
#include "NedCmd.h"
#include "NedTheme.h"
#include "NedMenu.h"
#include "NedKeyMap.h"
#include "NedUtilStr.h"

typedef struct
{
  unsigned            nItems;
  const pfnNedCmd_t  *aCmds;
} sNedMenuCmdMap_t;

// static void     NkmSetMenuHotKeys (void);
static flyKey_t NkmFindHotkey     (pfnNedCmd_t pfnCmd);
static void     NkmSetCommands    (unsigned nItems, const sNedKeyMap_t *pKeyMap);

// default key mappings for editor window
static const sNedKeyMap_t maNedKeyMapDefault[] =
{
  { FLY_KEY_CTRL_SPACE,        NedCmdMoveCenter },
  { FLY_KEY_CTRL_A,            NedCmdSelectAll },
  { FLY_KEY_CTRL_B,            NedCmdSearchBackward },
  { FLY_KEY_CTRL_C,            NedCmdEditCopy },
  { FLY_KEY_CTRL_D,            NedCmdSelectWord },
  { FLY_KEY_CTRL_E,            NedCmdSearchAgain },
  { FLY_KEY_CTRL_F,            NedCmdSearchForward },
  { FLY_KEY_CTRL_G,            NedCmdMoveGotoLine },
  { FLY_KEY_CTRL_H,            NedCmdBookmarkPrev },
  { FLY_KEY_TAB,               NedCmdEditIndent },
  { FLY_KEY_CTRL_J,            NedCmdBookmarkNext },
  { FLY_KEY_CTRL_K,            NedCmdEditCutEol },
  { FLY_KEY_CTRL_L,            NedCmdSelectLine },
  { FLY_KEY_ENTER,             NedCmdEditEnter },
  { FLY_KEY_CTRL_N,            NedCmdFileNew },
  { FLY_KEY_CTRL_O,            NedCmdFileOpen },
  { FLY_KEY_CTRL_P,            NedCmdMacroPlay },
  { FLY_KEY_CTRL_Q,            NedCmdMacroRecord },
  { FLY_KEY_CTRL_R,            NedCmdReplace },
  { FLY_KEY_CTRL_S,            NedCmdFileSave },
  { FLY_KEY_CTRL_T,            NedCmdEditToggleCase },
  { FLY_KEY_CTRL_U,            NedCmdEditCutLine },
  { FLY_KEY_CTRL_V,            NedCmdEditPaste },
  { FLY_KEY_CTRL_W,            NedCmdFileClose },
  { FLY_KEY_CTRL_X,            NedCmdEditCut },
  { FLY_KEY_CTRL_Y,            NedCmdEditRedo },
  { FLY_KEY_CTRL_Z,            NedCmdEditUndo },
  { FLY_KEY_ESC,               NedCmdSelectOff },
  { FLY_KEY_CTRL_BACKSLASH,    NedCmdSelectToggle },
  { FLY_KEY_CTRL_RIGHT_BRACE,  NedCmdMoveMatchBrace },
  { FLY_KEY_CTRL_CAROT,        NedCmdBookmarkToggle },
  { FLY_KEY_CTRL_MINUS,        NedCmdMovePosPrev },
  { FLY_KEY_BACKSPACE,         NedCmdEditBackspace },
  { FLY_KEY_UP,                NedCmdCursorUp },
  { FLY_KEY_DOWN,              NedCmdCursorDown },
  { FLY_KEY_LEFT,              NedCmdCursorLeft },
  { FLY_KEY_RIGHT,             NedCmdCursorRight },
  { FLY_KEY_HOME,              NedCmdCursorHome },
  { FLY_KEY_END,               NedCmdCursorEnd },
  { FLY_KEY_PGUP,              NedCmdCursorPgUp },
  { FLY_KEY_PGDN,              NedCmdCursorPgDn },
  { FLY_KEY_CTRL_UP,           NedCmdMoveFunctionUp },
  { FLY_KEY_CTRL_DOWN,         NedCmdMoveFunctionDown },
  { FLY_KEY_CTRL_LEFT,         NedCmdCursorWordLeft },
  { FLY_KEY_CTRL_RIGHT,        NedCmdCursorWordRight },
  { FLY_KEY_CTRL_HOME,         NedCmdCursorHome },
  { FLY_KEY_CTRL_END,          NedCmdCursorEnd },
  { FLY_KEY_CTRL_PGUP,         NedCmdCursorTop },
  { FLY_KEY_CTRL_PGDN,         NedCmdCursorBottom },
  { FLY_KEY_ALT_UP,            NedCmdCursorPgUp },
  { FLY_KEY_ALT_DOWN,          NedCmdCursorPgDn },
  { FLY_KEY_ALT_LEFT,          NedCmdCursorHome },
  { FLY_KEY_ALT_RIGHT,         NedCmdCursorEnd },
  { FLY_KEY_ALT_HOME,          NedCmdCursorHome },
  { FLY_KEY_ALT_END,           NedCmdCursorEnd },
  { FLY_KEY_ALT_PGUP,          NedCmdCursorTop },
  { FLY_KEY_ALT_PGDN,          NedCmdCursorBottom },
  { FLY_KEY_SHIFT_LEFT,        NedCmdCursorLeftSelect },
  { FLY_KEY_SHIFT_RIGHT,       NedCmdCursorRightSelect },
  { FLY_KEY_SHIFT_UP,          NedCmdCursorUpSelect },
  { FLY_KEY_SHIFT_DOWN,        NedCmdCursorDownSelect },
  { FLY_KEY_SHIFT_HOME,        NedCmdCursorHomeSelect },
  { FLY_KEY_SHIFT_END,         NedCmdCursorEndSelect },
  { FLY_KEY_SHIFT_PGUP,        NedCmdCursorPgUpSelect },
  { FLY_KEY_SHIFT_PGDN,        NedCmdCursorPgDnSelect },
  { FLY_KEY_CTRL_SHIFT_UP,     NedCmdMoveFunctionUpSelect },
  { FLY_KEY_CTRL_SHIFT_DOWN,   NedCmdMoveFunctionDownSelect },
  { FLY_KEY_CTRL_SHIFT_LEFT,   NedCmdCursorWordLeftSelect },
  { FLY_KEY_CTRL_SHIFT_RIGHT,  NedCmdCursorWordRightSelect },
  { FLY_KEY_CTRL_SHIFT_HOME,   NedCmdCursorHomeSelect },
  { FLY_KEY_CTRL_SHIFT_END,    NedCmdCursorEndSelect },
  { FLY_KEY_ALT_SHIFT_UP,      NedCmdCursorPgUpSelect },
  { FLY_KEY_ALT_SHIFT_DOWN,    NedCmdCursorPgDnSelect },
  { FLY_KEY_ALT_SHIFT_LEFT,    NedCmdCursorHomeSelect },
  { FLY_KEY_ALT_SHIFT_RIGHT,   NedCmdCursorEndSelect },
  { FLY_KEY_FN1,               NedCmdHelp },
  { FLY_KEY_FN2,               NedCmdFileOpenWildcard },
  { FLY_KEY_FN3,               NedCmdSearchAgain },
  { FLY_KEY_FN4,               NedCmdSearchProject },
  { FLY_KEY_FN5,               NedCmdReplaceProject },
  { FLY_KEY_FN6,               NedCmdSettingsTheme },
  { FLY_KEY_FN7,               NedCmdEditSortLines },
  { FLY_KEY_FN8,               NedCmdEditWrapText },
  { FLY_KEY_FN9,               NedCmdMoveErrPrev },
  { FLY_KEY_FN10,              NedCmdMoveErrNext },
  { FLY_KEY_FN11,              NedCmdFilePrevOpen },
  { FLY_KEY_FN12,              NedCmdFileNextOpen },
  { FLY_KEY_ALT_A,             NedCmdFileSaveAs },
  { FLY_KEY_ALT_B,             NedCmdDebug },
  { FLY_KEY_ALT_C,             NedCmdEditPbCopy },
  { FLY_KEY_ALT_D,             NedCmdMenuEdit },
  { FLY_KEY_ALT_E,             NedCmdDoNothing },
  { FLY_KEY_ALT_F,             NedCmdMenuFile },
  { FLY_KEY_ALT_G,             NedCmdMenuGoto },
  { FLY_KEY_ALT_H,             NedCmdMenuHelp },
  { FLY_KEY_ALT_I,             NedCmdDoNothing },
  { FLY_KEY_ALT_J,             NedCmdDoNothing },
  { FLY_KEY_ALT_K,             NedCmdExitSaveNone },
  { FLY_KEY_ALT_L,             NedCmdDoNothing },
  { FLY_KEY_ALT_M,             NedCmdDoNothing },
  { FLY_KEY_ALT_N,             NedCmdDoNothing },
  { FLY_KEY_ALT_O,             NedCmdMenuOption },
  { FLY_KEY_ALT_P,             NedCmdDoNothing },
  { FLY_KEY_ALT_Q,             NedCmdExitSaveAsk },
  { FLY_KEY_ALT_R,             NedCmdDoNothing },
  { FLY_KEY_ALT_S,             NedCmdMenuSearch },
  { FLY_KEY_ALT_T,             NedCmdHelpDateTime },
  { FLY_KEY_ALT_U,             NedCmdDoNothing },
  { FLY_KEY_ALT_V,             NedCmdEditPbPaste },
  { FLY_KEY_ALT_W,             NedCmdMenuWindow },
  { FLY_KEY_ALT_X,             NedCmdExitSaveAll },
  { FLY_KEY_ALT_Y,             NedCmdDoNothing },
  { FLY_KEY_ALT_Z,             NedCmdDoNothing },
  { FLY_KEY_BACK_TAB,          NedCmdEditUndent },
  { FLY_KEY_DELETE,            NedCmdEditDelete },
  { FLY_KEY_ALT_DASH,          NedCmdCursorTop },
  { FLY_KEY_ALT_EQUAL,         NedCmdCursorBottom },
  { FLY_KEY_ALT_SHIFT_DASH,    NedCmdCursorTopSelect },
  { FLY_KEY_ALT_SHIFT_EQUAL,   NedCmdCursorBottomSelect },
  { FLY_KEY_ALT_LEFT_BRACE,    NedCmdMoveFunctionUp },
  { FLY_KEY_ALT_RIGHT_BRACE,   NedCmdMoveFunctionDown },
  { FLY_KEY_ALT_COLON,         NedCmdCursorPgUp },
  { FLY_KEY_ALT_QUOTE,         NedCmdCursorPgDn },
  { FLY_KEY_ALT_COMMA,         NedCmdMoveScrollUp },
  { FLY_KEY_ALT_PERIOD,        NedCmdMoveScrollDown },
  { FLY_KEY_ALT_SLASH,         NedCmdEditToggleComment },
  { FLY_KEY_ALT_BACKSLASH,     NedCmdMoveToDefinition },
  { FLY_KEY_ALT_SPACE,         NedCmdRedrawScreen }
};

// actual editor keymappings (sparse map)
static pfnNedCmd_t maNedKeyMap[256];    // assumes keys are numbered 0-255

// see also NedKeyMap.h, as any MenuItem with -> must be mapped
static sNedMenuItem_t maNedFileMenuItems[] =
{
  { "_New",                 FLY_KEY_CTRL_N },
  { "_Open->",              FLY_KEY_CTRL_O },  // see also NEDFILE_INDEX_FILE_OPEN in NedKeyMap.h
  { "Open _Recent->",       FLY_KEY_NONE   },  // see also NEDFILE_INDEX_FILE_OPEN_RECENT in NedKeyMap.h
  { "Open _Wildcard...",    FLY_KEY_FN2    },
  { "_Save",                FLY_KEY_CTRL_S },
  { "Save _As...",          FLY_KEY_ALT_A  },
  { "Save Al_l",            FLY_KEY_NONE   },
  { "To_ggle Read Only",    FLY_KEY_NONE   },
  { "Toggle _Binary",       FLY_KEY_NONE   },
  { "Re_vert",              FLY_KEY_NONE   },
  { "_Close",               FLY_KEY_CTRL_W },
  { "Close All _Files",     FLY_KEY_NONE   },
  { "_Quit",                FLY_KEY_ALT_Q  },
  { "E_xit Save All",       FLY_KEY_ALT_X  }
};

static const pfnNedCmd_t maNedFileMenuCommands[NumElements(maNedFileMenuItems)] =
{
  NedCmdFileNew, NedCmdFileOpen, NedCmdFileOpenRecent, NedCmdFileOpenWildcard, NedCmdFileSave,
  NedCmdFileSaveAs, NedCmdFileSaveAll, NedCmdFileToggleRdOnly, NedCmdFileToggleBinary, NedCmdFileRevert,
  NedCmdFileClose,
  NedCmdFileCloseAll, NedCmdExitSaveAsk, NedCmdExitSaveAll
};

static sNedMenuItem_t maNedEditMenuItems[] =
{
  { "C_ut",                 FLY_KEY_CTRL_X         },
  { "_Copy",                FLY_KEY_CTRL_C         },
  { "_Paste",               FLY_KEY_CTRL_V         },
  { "_Undo",                FLY_KEY_CTRL_Z         },
  { "_Redo",                FLY_KEY_CTRL_Y         },
  { "Select Wor_d",         FLY_KEY_CTRL_D         },
  { "Select _Line",         FLY_KEY_CTRL_L         },
  { "Toggle _Select",       FLY_KEY_CTRL_BACKSLASH },
  { "S_ort Lines",          FLY_KEY_FN7            },
  { "_Wrap Text",           FLY_KEY_FN8            },
  { "Co_mment Lines",       FLY_KEY_ALT_SLASH      },
  { "_Toggle Case",         FLY_KEY_CTRL_T         }
};

static const pfnNedCmd_t maNedEditMenuCommands[NumElements(maNedEditMenuItems)] =
{
  NedCmdEditCut, NedCmdEditCopy, NedCmdEditPaste, NedCmdEditUndo, NedCmdEditRedo,
  NedCmdSelectWord, NedCmdSelectLine, NedCmdSelectToggle, NedCmdEditSortLines,
  NedCmdEditWrapText, NedCmdEditToggleComment, NedCmdEditToggleCase, 
};

static sNedMenuItem_t maNedSearchMenuItems[] =
{
  { "_Again",                 FLY_KEY_FN3           },
  { "_Backward...",           FLY_KEY_CTRL_B        },
  { "_Forward...",            FLY_KEY_CTRL_F        },
  { "_Replace...",            FLY_KEY_CTRL_R        },
  { "_Project Search...",     FLY_KEY_FN4           },
  { "Pro_ject Replace...",    FLY_KEY_FN5           },
  { "Goto Definition",        FLY_KEY_ALT_BACKSLASH },
  { "Set Search _Options...", FLY_KEY_NONE          }
};

static const pfnNedCmd_t maNedSearchMenuCommands[NumElements(maNedSearchMenuItems)] =
{
  NedCmdSearchAgain, NedCmdSearchBackward, NedCmdSearchForward, NedCmdReplace,
  NedCmdSearchProject, NedCmdReplaceProject, NedCmdMoveToDefinition, NedCmdSearchOptions
};

static sNedMenuItem_t maNedGotoMenuItems[] =
{
  { "_Goto Line...",          FLY_KEY_CTRL_G           },
  { "Go Bac_k",               FLY_KEY_CTRL_MINUS       },
  { "Toggle _Bookmark",       FLY_KEY_CTRL_CAROT       },
  { "_Jump To Next Bookmark", FLY_KEY_CTRL_J           },
  { "Jump To _Prev Bookmark", FLY_KEY_CTRL_H           },
  { "_Clear All Bookmarks",   FLY_KEY_NONE             },
  { "Pre_vious Error",        FLY_KEY_FN9              },
  { "Next _Error",            FLY_KEY_FN10             },
  { "Previous _Open File",    FLY_KEY_FN11             },
  { "_Next Open File",        FLY_KEY_FN12             },
  { "_Match Brace",           FLY_KEY_CTRL_RIGHT_BRACE }
};

static const pfnNedCmd_t maNedGotoMenuCommands[NumElements(maNedGotoMenuItems)] =
{
  NedCmdMoveGotoLine, NedCmdMovePosPrev, NedCmdBookmarkToggle, NedCmdBookmarkNext,
  NedCmdBookmarkPrev, NedCmdBookmarkClearAll, NedCmdMoveErrPrev, NedCmdMoveErrNext,
  NedCmdFilePrevOpen, NedCmdFileNextOpen, NedCmdMoveMatchBrace
};

// see also NedKeyMap.h, as any MenuItem with -> must be mapped
static sNedMenuItem_t maNedOptionMenuItems[] =
{
  { "Re_draw Screen",           FLY_KEY_ALT_SPACE },
  { "_Record Macro",            FLY_KEY_CTRL_Q },
  { "Play _Macro",              FLY_KEY_CTRL_P },
  { "Map _Keys->",              FLY_KEY_NONE   },  // see also NEDOPTION_INDEX_MAP_KEYS in NedKeyMap.h
  { "Color _Theme...",          FLY_KEY_FN6    },
  { "Edit _Settings",           FLY_KEY_NONE   },
  { "Ta_b Settings...",         FLY_KEY_NONE   },
  { "Line _Endings...",         FLY_KEY_NONE   },
  { "_Wrap Length...",          FLY_KEY_NONE   },
  { "_Project folders->",       FLY_KEY_NONE   },  // see also NEDOPTION_PROJECT_FOLDERS in NedKeyMap.h
  { "_Factory Settings",        FLY_KEY_NONE   }
};

static const pfnNedCmd_t maNedOptionMenuCommands[NumElements(maNedOptionMenuItems)] =
{
  NedCmdRedrawScreen, NedCmdMacroRecord, NedCmdMacroPlay, NedCmdSettingsMapKeys,
  NedCmdSettingsTheme, NedCmdSettingsEdit, NedCmdSettingsTab,
  NedCmdSettingsCrLf, NedCmdSettingsWrap, NedCmdProjectFolders, NedCmdSettingsFactory
};

// Set at run time. See NedMenuMapSetWindowItems()
static sNedMenuItem_t maNedWindowMenuItems[] =
{
  { "untitled",             FLY_KEY_NONE }
};

static const pfnNedCmd_t maNedWindowMenuCommands[NumElements(maNedWindowMenuItems)] =
{
  NedCmdDoNothing
};

static sNedMenuItem_t maNedHelpMenuItems[] =
{
  { "_About Ned",           FLY_KEY_NONE  },
  { "Ned _Manual",          FLY_KEY_FN1   },
  { "_View Key Bindings",   FLY_KEY_NONE  },
  { "Date and _Time",       FLY_KEY_ALT_T }
};

static const pfnNedCmd_t maNedHelpMenuCommands[NumElements(maNedHelpMenuItems)] =
{
  NedCmdHelpAbout, NedCmdHelp, NedCmdViewKeyBindings, NedCmdHelpDateTime
};

// if changing any menus or menu items, make sure to adjust mpaNedMenuCommands[]
// exception is the Window menu, which is built-in the fly from the file list
static sNedMenu_t maNedMenus[] =
{
  { "_File",   NumElements(maNedFileMenuItems),     maNedFileMenuItems },
  { "E_dit",   NumElements(maNedEditMenuItems),     maNedEditMenuItems    },
  { "_Search", NumElements(maNedSearchMenuItems),   maNedSearchMenuItems  },
  { "_Goto",   NumElements(maNedGotoMenuItems),     maNedGotoMenuItems    },
  { "_Option", NumElements(maNedOptionMenuItems),   maNedOptionMenuItems  },
  { "_Window", NumElements(maNedWindowMenuItems),   maNedWindowMenuItems  },  // see NedMenuMapSetWindowItems()
  { "_Help",   NumElements(maNedHelpMenuItems),     maNedHelpMenuItems    }
};

static sNedMenuBar_t msMenuBar =
{
  NumElements(maNedMenus),
  maNedMenus
};

// map menu bar items to commands. MUST agree with enum sNedMenuIndex_t
static sNedMenuCmdMap_t maNedMenuCmdMap[NumElements(maNedMenus)] =
{
  { NumElements(maNedFileMenuCommands),   maNedFileMenuCommands },
  { NumElements(maNedEditMenuCommands),   maNedEditMenuCommands },
  { NumElements(maNedSearchMenuCommands), maNedSearchMenuCommands },
  { NumElements(maNedGotoMenuCommands),   maNedGotoMenuCommands },
  { NumElements(maNedOptionMenuCommands), maNedOptionMenuCommands },
  { NumElements(maNedWindowMenuCommands), maNedWindowMenuCommands },
  { NumElements(maNedHelpMenuCommands),   maNedHelpMenuCommands }
};


/*!------------------------------------------------------------------------------------------------
  Set keymap and menu items to factory defaults. Done on init before loading any overriding
  settings. Can also happen via menu `Option/Factory Defaults...`.

  @ingroup  ned_keymap

  @return   Pointer to command or NedCmdDoNothing() if not found.
*///-----------------------------------------------------------------------------------------------
void NedKeyMapFactory(void)
{
  // make sure two menu arrays match
  FlyAssertDbg(NumElements(maNedFileMenuCommands)   == NumElements(maNedFileMenuItems));
  FlyAssertDbg(NumElements(maNedEditMenuCommands)   == NumElements(maNedEditMenuItems));
  FlyAssertDbg(NumElements(maNedSearchMenuCommands) == NumElements(maNedSearchMenuItems));
  FlyAssertDbg(NumElements(maNedGotoMenuCommands)   == NumElements(maNedGotoMenuItems));
  FlyAssertDbg(NumElements(maNedOptionMenuCommands) == NumElements(maNedOptionMenuItems));
  FlyAssertDbg(NumElements(maNedHelpMenuCommands)   == NumElements(maNedHelpMenuItems));

  memset(maNedKeyMap, 0, sizeof(maNedKeyMap));
  NkmSetCommands(NumElements(maNedKeyMapDefault), maNedKeyMapDefault);

}

/*!------------------------------------------------------------------------------------------------
  Translate common cursor keys so that things like menus and MsgLineEdit() don't need to know
  about commands. For example, if Ctrl-A was remapped from NedCmdSelectAll, to NedCmdCursorHome,
  this would translate FLY_KEY_CTRL_A to FLY_KEY_HOME. Only translates basic Cursor and editing keys.

  @ingroup  ned_keymap

  @return   key to use
*///-----------------------------------------------------------------------------------------------
flyKey_t NedKeyMapTranslateKey(flyKey_t key)
{
  flyKey_t      newKey = key;
  pfnNedCmd_t   pfnCmd;

  pfnCmd = NedKeyMapGetCommand(NED_KEY_FROM_FLY(key));
  if(pfnCmd == NedCmdCursorUp)
    newKey = FLY_KEY_UP;
  else if(pfnCmd == NedCmdCursorDown)
    newKey = FLY_KEY_DOWN;
  else if(pfnCmd == NedCmdCursorLeft)
    newKey = FLY_KEY_LEFT;
  else if(pfnCmd == NedCmdCursorRight)
    newKey = FLY_KEY_RIGHT;
  else if(pfnCmd == NedCmdCursorHome)
    newKey = FLY_KEY_HOME;
  else if(pfnCmd == NedCmdCursorEnd)
    newKey = FLY_KEY_END;
  else if(pfnCmd == NedCmdCursorPgUp)
    newKey = FLY_KEY_PGUP;
  else if(pfnCmd == NedCmdCursorPgDn)
    newKey = FLY_KEY_PGDN;
  else if(pfnCmd == NedCmdCursorTop)
    newKey = FLY_KEY_CTRL_PGUP;
  else if(pfnCmd == NedCmdCursorBottom)
    newKey = FLY_KEY_CTRL_PGDN;
  else if(pfnCmd == NedCmdCursorWordLeft)
    newKey = FLY_KEY_CTRL_LEFT;
  else if(pfnCmd == NedCmdCursorWordRight)
    newKey = FLY_KEY_CTRL_RIGHT;
  else if(pfnCmd == NedCmdEditBackspace)
    newKey = FLY_KEY_BACKSPACE;
  else if(pfnCmd == NedCmdEditDelete)
    newKey = FLY_KEY_DELETE;

  return newKey;
}

/*!------------------------------------------------------------------------------------------------
  Based on a key, get a pointer to the mapped command for this key. Note, printable ASCII keys and
  Unicode characters (UTF-8) are not remappable, they always insert themselves.

  @ingroup  ned_keymap
  @param    key     a nedKey_t, see NedKeyMapGetKey()

  @return   Pointer to command or NULL if no command mapped to that key
*///-----------------------------------------------------------------------------------------------
pfnNedCmd_t NedKeyMapGetCommand(nedKey_t key)
{
  pfnNedCmd_t   pfnCmd;
  if( (key >= ' ') && (key <= '~') )
    pfnCmd = NedCmdEditInsertSelf;
  else if(NED_KEY_IS_FLY(key))
    pfnCmd = maNedKeyMap[NED_KEY_TO_FLY(key)];
  else
    pfnCmd = NedCmdEditInsertSelf;
  return pfnCmd;
}

/*-------------------------------------------------------------------------------------------------
  Return expected length of a UTF-8 character from its lead byte, or 0 if not a lead byte.
-------------------------------------------------------------------------------------------------*/
static unsigned NkmUtf8LeadLen(uint8_t c)
{
  unsigned len = 0;
  if(c < 0x80)
    len = 1;
  else if(c >= 0xc2 && c <= 0xdf)
    len = 2;
  else if(c >= 0xe0 && c <= 0xef)
    len = 3;
  else if(c >= 0xf0 && c <= 0xf4)
    len = 4;
  return len;
}

/*!------------------------------------------------------------------------------------------------
  Get the next key (may be from a macro). Like FlyKeyGetKey(), but returns a nedKey_t:

  1. FlyKey keys 0x00-0x7f (ASCII and Ctrl keys) are returned as is
  2. FlyKey keys 0x80-0xff (e.g. FLY_KEY_UP, FLY_KEY_ALT_G) are returned as NED_KEY_FROM_FLY(key)
  3. Other UTF-8 characters are returned as a Unicode code point (e.g. 0x16ba)

  The Option-key UTF-8 sequences known to FlyKey (e.g. c2 a9 for Alt-G on macOS) stay Alt keys. An
  invalid UTF-8 sequence returns NED_KEY_NONE.

  @ingroup  ned_keymap

  @return   nedKey_t
*///-----------------------------------------------------------------------------------------------
nedKey_t NedKeyMapGetKey(void)
{
  uint8_t   aBytes[FLY_KEY_LAST_BYTES_MAX];
  flyKey_t  key;
  unsigned  nBytes;
  unsigned  len;
  nedKey_t  c;

  key     = FlyKeyGetKey();
  nBytes  = FlyKeyLastBytes(aBytes, sizeof(aBytes));

  // a FlyKey key (ASCII, escape sequence, Option-key sequence, macro) never ends in its own value
  if(nBytes == 0 || aBytes[0] < 0x80 || key != aBytes[nBytes - 1])
    return NED_KEY_FROM_FLY(key);

  // FlyKey returned the last byte of a non-matching sequence that is a whole UTF-8 character
  if(NedUtf8CharLen(aBytes, nBytes) == nBytes)
    c = NedUtf8CharGet(aBytes);

  // ASCII after an invalid sequence
  else if(key < 0x80)
    return NED_KEY_FROM_FLY(key);

  // key is a UTF-8 lead byte: get the continuation bytes
  else
  {
    len = NkmUtf8LeadLen(key);
    if(len < 2)
      return NED_KEY_NONE;
    aBytes[0] = key;
    nBytes    = 1;
    while(nBytes < len)
    {
      key = FlyKeyGetKey();
      if(FlyKeyLastBytes(&aBytes[nBytes], 1) != 1 || (aBytes[nBytes] & 0xc0) != 0x80 || key != aBytes[nBytes])
        return NED_KEY_FROM_FLY(key);
      ++nBytes;
    }
    if(NedUtf8CharLen(aBytes, nBytes) != nBytes)
      return NED_KEY_NONE;
    c = NedUtf8CharGet(aBytes);
  }

  // code points used for FlyKey keys 0x80-0xff can't be typed
  if(c >= NED_KEY_FLY_BASE && c <= NED_KEY_FLY_MAX)
    c = NED_KEY_NONE;

  return c;
}

/*!------------------------------------------------------------------------------------------------
  Get the UTF-8 bytes to insert for a key. A FlyKey key 0x80-0xff (e.g. Alt-R) that was mapped to
  NedCmdEditInsertSelf inserts its UTF-8 sequence (e.g. c2 ae), if it had one. Must be called right
  after NedKeyMapGetKey() returned the key.

  @ingroup  ned_keymap
  @param    key     nedKey_t from NedKeyMapGetKey()
  @param    pUtf8   receives 1-4 bytes, not '\0' terminated

  @return   number of bytes 1-4, or 0 if nothing to insert
*///-----------------------------------------------------------------------------------------------
unsigned NedKeyMapKeyToUtf8(nedKey_t key, uint8_t *pUtf8)
{
  uint8_t   aBytes[FLY_KEY_LAST_BYTES_MAX];
  unsigned  len;

  if(key >= NED_KEY_FLY_MIN && key <= NED_KEY_FLY_MAX)
  {
    len = FlyKeyLastBytes(aBytes, sizeof(aBytes));
    if(len < 2 || NedUtf8CharLen(aBytes, len) != len)
      return 0;
    key = NedUtf8CharGet(aBytes);
  }

  return NedUtf8CharPut(pUtf8, key);
}

/*!------------------------------------------------------------------------------------------------
  Attach this command to this key. Will also update menus.

  @ingroup  ned_keymap

  @return   TRUE if successful
*///-----------------------------------------------------------------------------------------------
bool_t NedKeyMapSetCommand(const char *szKeyName, const char *szCmdName)
{
  flyKey_t    key;
  pfnNedCmd_t pfnCmd;
  bool_t      fWorked = FALSE;

  NedLogPrintfEx(NEDLOG_KEY, "NedKeyMapSetCommand(%s, %s)\n", szKeyName, szCmdName);

  key = FlyKeyFromName(szKeyName);
  pfnCmd = NedCmdGetCommand(szCmdName);
  if((key != FLY_KEY_NONE) && (pfnCmd != NULL))
  {
    maNedKeyMap[key] = pfnCmd;
    NedMenuMapAdjustMenuKeys();
    fWorked = TRUE;
  }
  return fWorked;
}

/*-------------------------------------------------------------------------------------------------
  Return TRUE if this key is mapped to the default commmand (which may be NULL aka no command)
-------------------------------------------------------------------------------------------------*/
static bool_t NkmIsDefault(flyKey_t key)
{
  unsigned    i;
  bool_t      fIsDefault = TRUE;

  for(i=0; i<NumElements(maNedKeyMapDefault); ++i)
  {
    if(maNedKeyMapDefault[i].key == key)
    {
      if(maNedKeyMap[key] != maNedKeyMapDefault[i].pfnCmd)
        fIsDefault = FALSE;
      break;
    }
  }

  // if not in maNedKeyMapDefault[], should be NULL by default
  if((i == NumElements(maNedKeyMapDefault)) && (maNedKeyMap[key] != NULL))
    fIsDefault = FALSE;

  if(!fIsDefault)
    NedLogPrintfEx(NEDLOG_KEY, "NkmIsDefault() key %u is not default CMD\n", key);

  return fIsDefault;
}

/*!------------------------------------------------------------------------------------------------
  Get command/key pairs that are mapped different than factory. Use index 0-n.

  @ingroup  ned_keymap

  @param    idx     index 0-n
  @param    pKey    pointer to returned key if non-NULL return of ::pfnNedCmt_t

  @return   Pointer to Nth mapped command, or NULL if no more mapped commands (index too high).
*///-----------------------------------------------------------------------------------------------
pfnNedCmd_t NedKeyMapGetMapped(unsigned idx, flyKey_t *pKey)
{
  flyKey_t    key;

  NedLogPrintfEx(NEDLOG_KEY, "NedKeyMapGetMapped(%u)\n", idx);

  for(key=0; key<FLY_KEY_NONE; ++key)
  {
    if(!NkmIsDefault(key))
    {
      NedLogPrintfEx(NEDLOG_KEY, "  Not default key %u, idx %u\n", key, idx);
      if(idx == 0)
      {
        *pKey = key;
        return maNedKeyMap[key];
      }
      --idx;
    }
  }

  NedLogPrintfEx(NEDLOG_KEY, "  No more mapped keys\n");
  return NULL;
}

/*!------------------------------------------------------------------------------------------------
  Returns the 1st (numerically) key mapped to this command

  @param    pfnCmd
  @return   Return the key, or FLY_KEY_NONE if not mapped
*///-----------------------------------------------------------------------------------------------
flyKey_t NedKeyMapGetKeyFromCmd(pfnNedCmd_t pfnCmd)
{
  unsigned    i;

  for(i=0; i<NumElements(maNedKeyMap); ++i)
  {
    if(maNedKeyMap[i] == pfnCmd)
      return (flyKey_t)i;
  }

  return FLY_KEY_NONE;
}

/*!------------------------------------------------------------------------------------------------
  Intialize the menu subsystem for ned

  @ingroup  ned_keymap

  @return   Pointer to a menu handle
*///-----------------------------------------------------------------------------------------------
void * NedMenuMapInit(nedThemeIndex_t themeIndex)
{
  return NedMenuNew(&msMenuBar, themeIndex);
}

/*!------------------------------------------------------------------------------------------------
  Get the command from a menu and item within that menu. Helper to menuing system, as the generic
  menuing system knows nothing about ned commands.

  @ingroup  ned_keymap
  @param    menu    0-n, menu bar index (e.g. File or Edit)
  @param    item    0-n, item within menu index (e.g. New File or Open File)

  @return   Pointer to command or NedCmdDoNothing() if bad parameters.
*///-----------------------------------------------------------------------------------------------
pfnNedCmd_t NedMenuMapGetCommand(unsigned menu, unsigned item)
{
  pfnNedCmd_t   pfnCmd = NedCmdDoNothing;

  FlyAssertDbg(NumElements(maNedMenus) == NumElements(maNedMenuCmdMap));
  FlyAssertDbg(menu < NumElements(maNedMenuCmdMap));

  if(menu != NEDMENUINDEX_WINDOW && (menu < NumElements(maNedMenuCmdMap)))
  {
    FlyAssertDbg(item < maNedMenuCmdMap[menu].nItems);
    if( item < maNedMenuCmdMap[menu].nItems )
      pfnCmd = maNedMenuCmdMap[menu].aCmds[item];
  }
  return pfnCmd;
}

/*!------------------------------------------------------------------------------------------------
  Specialy function to put filenames in the Window menu. Sets up the menu model. Note that the
  filenames themselves (but not the array of pointers), must stay in memory function is called
  again. This function just points the menu to those names.

  Does not redraw the menu.

  @ingroup  ned_keymap
  @param    nItems        number of items for this menu
  @param    ppFilenames   an array of pointers to preallocated filenames

  @return   none
*///-----------------------------------------------------------------------------------------------
void NedMenuMapSetWindowItems(unsigned nItems, const char **ppFilenames)
{
  sNedMenuItem_t  *aWindowMenuItems;
  unsigned         i;

  // free the old memory if it was allocated
  if(maNedMenus[NEDMENUINDEX_WINDOW].aItems != maNedWindowMenuItems)
  {
    free((void *)maNedMenus[NEDMENUINDEX_WINDOW].aItems);
  }

  // get new memory
  aWindowMenuItems = malloc(sizeof(sNedMenuItem_t) * nItems);
  FlyAssert(aWindowMenuItems);
  memset(aWindowMenuItems, 0, sizeof(sNedMenuItem_t) * nItems);

  for(i=0; i<nItems; ++i)
  {
    aWindowMenuItems[i].szName = ppFilenames[i];
    aWindowMenuItems[i].hotkey = FLY_KEY_NONE;
  }
  maNedMenus[NEDMENUINDEX_WINDOW].numItems  = nItems;
  maNedMenus[NEDMENUINDEX_WINDOW].aItems    = aWindowMenuItems;
  maNedMenus[NEDMENUINDEX_WINDOW].fNoHotKey = TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Set up submenu handlers. This is for dealing with pick lists like File/Recently Opened->

  @ingroup  ned_keymap
  @param    nItems        number of items for this menu
  @param    aSubMenus     an array of which submenus to attach the functions to

  @return   none
*///-----------------------------------------------------------------------------------------------
void NedMenuMapSetSubMenus(void *hMenu, unsigned nItems, sNedKeyMapSubMenu_t *aSubMenus)
{
  sNedMenuItem_t *pMenuItem;
  unsigned        i;

  for(i=0; i<nItems; ++i)
  {
    pMenuItem = (sNedMenuItem_t *)NedMenuItemPtr(hMenu, aSubMenus[i].nMenu, aSubMenus[i].nItem);
    if(pMenuItem)
    {
      NedLogPrintfEx(NEDLOG_KEY, "NedMenuMapSetSubMenus(%u, %u)\n", aSubMenus[i].nMenu, aSubMenus[i].nItem);
      pMenuItem->pfnSubMenu = aSubMenus[i].pfnSubMenu;
    }
  }
}

/*-------------------------------------------------------------------------------------------------
  Goes through menus and updates hotkeys. Used after setting up new hotkeys.
-------------------------------------------------------------------------------------------------*/
void NedMenuMapAdjustMenuKeys(void)
{
  unsigned      menu;
  unsigned      item;
  pfnNedCmd_t   pfnCmd;
  flyKey_t      key;
  sNedMenuItem_t   *pMenuItem;

  for(menu=0; menu<NumElements(maNedMenuCmdMap); ++menu)
  {
    for(item = 0; item<maNedMenuCmdMap[menu].nItems; ++item)
    {
      // Window menu doesn't have hotkeys
      if(menu == NEDMENUINDEX_WINDOW)
        pfnCmd = NULL;

      // might have a hotkey for the menu item
      else
        pfnCmd = NedMenuMapGetCommand(menu, item);

      // see if the menu has a hotkey
      if( pfnCmd && (pfnCmd != NedCmdDoNothing) )
      {
        key =  NkmFindHotkey(pfnCmd);
        pMenuItem = (sNedMenuItem_t *)(&maNedMenus[menu].aItems[item]);
        pMenuItem->hotkey = key;
      }
    }
  }
}

/*-------------------------------------------------------------------------------------------------
  Find the first key that is bound to this command, or FLY_KEY_NONE if no match.
-------------------------------------------------------------------------------------------------*/
static flyKey_t NkmFindHotkey(pfnNedCmd_t pfnCmd)
{
  flyKey_t  key = FLY_KEY_NONE;
  unsigned  i;

  if(pfnCmd)
  {
    for(i=0; i<NumElements(maNedKeyMap); ++i)
    {
      if(maNedKeyMap[i] == pfnCmd)
      {
        key = (flyKey_t)i;
        break;
      }
    }
  }
  return key;
}

/*-------------------------------------------------------------------------------------------------
  Set commands from a packed table to a sparse table
-------------------------------------------------------------------------------------------------*/
static void NkmSetCommands(unsigned nItems, const sNedKeyMap_t *pKeyMap)
{
  unsigned  i;

  for(i = 0; i < nItems; ++i)
  {
    maNedKeyMap[pKeyMap[i].key] = pKeyMap[i].pfnCmd;
  }
}
