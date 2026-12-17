/*!************************************************************************************************
  @file NedCmd.h

  @brief  Ned Command API - Commands bind the underlying buffer/point operations with the screen

  Copyright (c) 2026 Drew Gislason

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

  @defgroup ned_cmd Ned Command - This is the entire list of commands available to the user, either
  through keys or menus.

  Commands rely on the state of the Editor. They do not take any inputs or return any outputs,
  other than modifying the state of the editor. The editor knows which file is currently displayed,
  and where the cursor is and how the visible window is posiitioned.

  For example: NedCmdCursorUp() will move the cursor up one line, unless already at the top of the
  file. This may cause the visible screen to scroll, but will not affect the data in the
  file/buffers. It will preserve the column on screen if the line above is not shorter.

  Multiple keys or menu items may be mapped to the same command. Some commands aren't mapped to by
  any keys or menus, but are available under the menu "Option/DoCommand...". See the module
  NedKeyMap.c for how keys are mapped to commands intially.

*///***********************************************************************************************
#ifndef NED_CMD_H
#define NED_CMD_H

#include "Ned.h"

// bit flags, helps with selection, undo, etc...
typedef unsigned nedCmdFlags_t;
#define NEDCMD_FLAG_SELECT      0x0001
#define NEDCMD_FLAG_EDIT        0x0002
#define NEDCMD_FLAG_CUT         0x0004
#define NEDCMD_FLAG_NO_OP       0x0008

typedef void (*pfnNedCmd_t)(void);

const char *  NedCmdGetName         (pfnNedCmd_t pfnCmd);
pfnNedCmd_t   NedCmdGetCommand      (const char * szName);
const char  **NedCmdGetAllCommands  (unsigned *pNumCmds);
bool_t        NedCmdIs              (pfnNedCmd_t pfnCmd, unsigned isFlags);
nedCmdFlags_t NedCmdFlags           (pfnNedCmd_t pfnCmd);

// list of all commands alphabetically
void NedCmdBookmarkClearAll       (void);
void NedCmdBookmarkNext           (void);
void NedCmdBookmarkPrev           (void);
void NedCmdBookmarkToggle         (void);

void NedCmdCursorUp               (void);
void NedCmdCursorUpSelect         (void);
void NedCmdCursorDown             (void);
void NedCmdCursorDownSelect       (void);
void NedCmdCursorLeft             (void);
void NedCmdCursorRight            (void);
void NedCmdCursorLeftSelect       (void);
void NedCmdCursorRightSelect      (void);
void NedCmdCursorTop              (void);
void NedCmdCursorTopSelect        (void);
void NedCmdCursorBottom           (void);
void NedCmdCursorBottomSelect     (void);
void NedCmdCursorHome             (void);
void NedCmdCursorHomeSelect       (void);
void NedCmdCursorEnd              (void);
void NedCmdCursorEndSelect        (void);
void NedCmdCursorPgUp             (void);
void NedCmdCursorPgUpSelect       (void);
void NedCmdCursorPgDn             (void);
void NedCmdCursorPgDnSelect       (void);
void NedCmdCursorWordLeft         (void);
void NedCmdCursorWordLeftSelect   (void);
void NedCmdCursorWordRight        (void);
void NedCmdCursorWordRightSelect  (void);

void NedCmdDebug                  (void);
void NedCmdDoNothing              (void);

void NedCmdEditBackspace          (void);
void NedCmdEditCopy               (void);
void NedCmdEditCut                (void);
void NedCmdEditCutEol             (void);
void NedCmdEditCutLine            (void);
void NedCmdEditCutWord            (void);
void NedCmdEditDelete             (void);
void NedCmdEditEnter              (void);
void NedCmdEditIndent             (void);
void NedCmdEditInsertSelf         (void);
void NedCmdEditPaste              (void);
void NedCmdEditPbCopy             (void);
void NedCmdEditPbPaste            (void);
void NedCmdEditRedo               (void);
void NedCmdEditSortLines          (void);
void NedCmdEditToggleCase         (void);
void NedCmdEditToggleComment      (void);
void NedCmdEditUndent             (void);
void NedCmdEditUndo               (void);
void NedCmdEditWrapText           (void);

void NedCmdExitSaveAll            (void);
void NedCmdExitSaveAsk            (void);
void NedCmdExitSaveNone           (void);

void NedCmdFileClose              (void);
void NedCmdFileCloseAll           (void);
void NedCmdFileNew                (void);
void NedCmdFileNextOpen           (void);
void NedCmdFilePrevOpen           (void);
void NedCmdFileOpen               (void);
void NedCmdFileOpenRecent         (void);
void NedCmdFileOpenWildcard       (void);
void NedCmdFileRevert             (void);
void NedCmdFileSave               (void);
void NedCmdFileSaveAs             (void);
void NedCmdFileSaveAll            (void);
void NedCmdFileToggleRdOnly       (void);
void NedCmdFileToggleBinary       (void);

void NedCmdHelp                   (void);
void NedCmdHelpAbout              (void);
void NedCmdHelpDateTime           (void);

void NedCmdMacroRecord            (void);
void NedCmdMacroPlay              (void);

void NedCmdMenuFile               (void);
void NedCmdMenuEdit               (void);
void NedCmdMenuSearch             (void);
void NedCmdMenuGoto               (void);
void NedCmdMenuOption             (void);
void NedCmdMenuWindow             (void);
void NedCmdMenuHelp               (void);

void NedCmdMoveCenter             (void);
void NedCmdMoveErrNext            (void);
void NedCmdMoveErrPrev            (void);
void NedCmdMoveFunctionDown       (void);
void NedCmdMoveFunctionDownSelect (void);
void NedCmdMoveFunctionUp         (void);
void NedCmdMoveFunctionUpSelect   (void);
void NedCmdMoveGotoLine           (void);
void NedCmdMoveMatchBrace         (void);
void NedCmdMovePosNext            (void);
void NedCmdMovePosPrev            (void);
void NedCmdMoveScrollUp           (void);
void NedCmdMoveScrollDown         (void);
void NedCmdMoveToDefinition       (void);

void NedCmdProjectFolders         (void);
void NedCmdRedrawScreen           (void);

void NedCmdReplace                (void);
void NedCmdReplaceProject         (void);
void NedCmdSearchAgain            (void);
void NedCmdSearchBackward         (void);
void NedCmdSearchForward          (void);
void NedCmdSearchOptions          (void);
void NedCmdSearchProject          (void);

void NedCmdSelectAll              (void);
void NedCmdSelectLine             (void);
void NedCmdSelectOff              (void);
void NedCmdSelectToggle           (void);
void NedCmdSelectWord             (void);

void NedCmdSettingsCrLf           (void);
void NedCmdSettingsEdit           (void);
void NedCmdSettingsFactory        (void);
void NedCmdSettingsMapKeys        (void);
void NedCmdSettingsTab            (void);
void NedCmdSettingsTheme          (void);
void NedCmdSettingsWrap           (void);
void NedCmdViewKeyBindings        (void);

#endif // NED_CMD_H
