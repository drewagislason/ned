/*!************************************************************************************************
  @file NedView.c

  @brief  NedView, NedMsg and NedMenu comprise the view of Ned.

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

  @defgroup ned_view Ned View - The API for displaying a file on-screen

  Goals of the view:

  1. Encasulate all things view
  2. Works as-is on NedWin (ANSI), for text terminals
  3. Should be able to work under Windows, macOS, iOS, Android or any other
  4. Handles redrawing screen, positioning cursor
  5. Used by menu subsystem

  @ingroup  ned_view

*///***********************************************************************************************
#include "Ned.h"
#include "NedLog.h"
#include "NedWin.h"
#include "NedLanguage.h"
#include "NedSyntax.h"
#include "NedView.h"

#define NEDVIEW_SANCHK    22222U            // sanity check

#define NEDVIEW_DIRTY     1
#define NEDVIEW_CLEAN     0

typedef struct
{
  unsigned            sanchk;
  unsigned            screenRows;
  unsigned            screenCols;
  unsigned            editRows;
  long                tabSize;
  uint8_t            *pDirtyRows;     // allocated, contains # of screenRows bytes
  nedSynState_t      *pRowState;      // allocated, syntax state at start of each row when drawn
  void               *pWin;           // pointer to window where to draw things
  const nedTheme_t   *pTheme;         // pointer to color screen for colorization
} sNedView_t;


/*!------------------------------------------------------------------------------------------------
  Initialize entire view system. Must use NedViewNew() to create a view.

  @return   TRUE if initialized. FALSE if error.
*///-----------------------------------------------------------------------------------------------
bool_t NedViewInit(void)
{
  return NedWinInit();
}

/*!------------------------------------------------------------------------------------------------
  Pick the main view window

  @return   TRUE if initialized. FALSE if error.
*///-----------------------------------------------------------------------------------------------
void NedViewPickView(hNedView_t hView)
{
  sNedView_t    *pView = hView;
  NedWinPick(pView->pWin);
}

/*!------------------------------------------------------------------------------------------------
  Get the current window handle

  @param    hView   a valid view, see NedViewNew()
  @return   TRUE if initialized. FALSE if error.
*///-----------------------------------------------------------------------------------------------
void *NedViewWinGetPicked(hNedView_t hView)
{
  (void)hView;
  return NedWinGetPicked();
}

/*!------------------------------------------------------------------------------------------------
  Pick the window

  @param    hView   a valid view, see NedViewNew()
  @param    pWin    a pointer to a window within the view
  @return TRUE if initialized. FALSE if error.
*///-----------------------------------------------------------------------------------------------
void NedViewWinPick(hNedView_t hView, void *pWin)
{
  (void)hView;
  NedWinPick(pWin);
}

/*!------------------------------------------------------------------------------------------------
  Create a view.

  @param    pTheme
  @return   TRUE if changed pEditor->screenRows, pEditor->screenCols. FALSE if same as before.
*///-----------------------------------------------------------------------------------------------
hNedView_t NedViewNew(const nedTheme_t *pTheme)
{
  sNedView_t    *pView;

  pView = malloc(sizeof(sNedView_t));
  if(pView)
  {
    memset(pView, 0, sizeof(sNedView_t));
    pView->sanchk = NEDVIEW_SANCHK;
    pView->pTheme = pTheme;
    NedViewCheckScreenSize(pView);
    pView->pWin   = NedWinGetBackdrop();
    pView->pDirtyRows = malloc(pView->editRows);
    if(pView->pRowState == NULL)
      pView->pRowState = calloc(pView->editRows ? pView->editRows : 1, sizeof(nedSynState_t));
    if(pView->pDirtyRows && pView->pRowState)
      NedViewInvalidateAll(pView);
    else
      NedViewFree(pView);
  }


  return pView;
}

/*!------------------------------------------------------------------------------------------------
  Free the view.

  @param    hView     view handle
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewFree(hNedView_t hView)
{
  sNedView_t    *pView = hView;

  if(NedViewIsView(pView))
  {
    if(pView->pDirtyRows)
    {
      free(pView->pDirtyRows);
      pView->pDirtyRows = NULL;
    }
    if(pView->pRowState)
    {
      free(pView->pRowState);
      pView->pRowState = NULL;
    }
    memset(pView, 0, sizeof(sNedView_t));
    free(pView);
  }
}

/*!------------------------------------------------------------------------------------------------
  Is this a view handle?

  @param    hView     view handle
  @return   TRUE if yes, FALSE if not a view handle.
*///-----------------------------------------------------------------------------------------------
bool_t NedViewIsView (hNedView_t hView)
{
  sNedView_t    *pView = hView;
  return (pView && (pView->sanchk == NEDVIEW_SANCHK)) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Show the view to the log

  @param    hView     valid view handle
  @return   TRUE if yes, FALSE if not a view handle.
*///-----------------------------------------------------------------------------------------------
void NedViewLogShow(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  unsigned        i;

  NedLogPrintf("NedView(%p) ", pView);
  if(!NedViewIsView(pView))
    NedLogPrintf("<<< INVALID!!!\n");
  else
  {
    NedLogPrintf("screenRows %u, screenCols %u, editRows %u\n  [",
      pView->screenRows, pView->screenCols, pView->editRows);
    for(i=0; i<pView->editRows; ++i)
    {
      NedLogPrintf("%u,", pView->pDirtyRows[i]);
    }
    NedLogPrintf("]\n");
  }
}

/*!------------------------------------------------------------------------------------------------
  Checks screen size to see if it's changed. If so, adjusts the underlying windowing system and
  the view to reflect new size. Invalidates all rows if changed.

  @param    hView     valid view handle
  @return   TRUE if screen size has changed and there is a need to redraw
*///-----------------------------------------------------------------------------------------------
bool_t NedViewCheckScreenSize(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  winPos_t        screenRows;
  winPos_t        screenCols;
  unsigned        newEditRows;
  uint8_t        *pNewDirtyRows;
  nedSynState_t  *pNewRowState;
  bool_t          fUpdated = FALSE;

  if(NedViewIsView(pView))
  {
    NedWinGetScreenSize(&screenRows, &screenCols);
    if((screenRows != pView->screenRows) || (screenCols != pView->screenCols))
    {
      // note: this works for editor window because it uses backdrop.
      // If editor window ever changes from backdrop it's own window, then that must be adjusted too.
      NedWinAdjustScreen(screenRows, screenCols);
      pView->screenRows = (unsigned)screenRows;
      pView->screenCols = (unsigned)screenCols;

      // determine edit rows
      if(pView->screenRows > NUM_OTHER_ROWS)
        newEditRows = pView->screenRows - NUM_OTHER_ROWS;
      else
        newEditRows = 0;

      // if growing # of edit rows, allocate them now. All rows will be invalid.
      if(newEditRows > pView->editRows)
      {
        pNewDirtyRows = malloc(newEditRows);
        FlyAssert(pNewDirtyRows);
        free(pView->pDirtyRows);
        pView->pDirtyRows = pNewDirtyRows;
        pNewRowState = calloc(newEditRows, sizeof(nedSynState_t));
        FlyAssert(pNewRowState);
        free(pView->pRowState);
        pView->pRowState = pNewRowState;
      }
      pView->editRows   = newEditRows;

      NedLogPrintfEx(NEDLOG_VIEW, "UPDATED: NedViewCheckScreenSize(screenRows %u, screenCols %u, editRows %u\n",
          pView->screenRows, pView->screenCols, pView->editRows);

      // columns or rows may have grown, redraw lines
      NedViewInvalidateAll(hView);
      fUpdated = TRUE;
    }
  }
  return fUpdated;
}

/*!------------------------------------------------------------------------------------------------
  Set the theme for the view. Will cause everthing to be redrawn.

  @param    hView     handle for view
  @param    pTheme    pointer to theme colors
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewSetTheme(hNedView_t hView, const nedTheme_t *pTheme)
{
  sNedView_t     *pView = hView;

  FlyAssert(pTheme);
  if(NedViewIsView(pView))
    pView->pTheme = pTheme;
}

/*!------------------------------------------------------------------------------------------------
  Get # of editor text rows (not including menu row, status bar, etc...)

  @param    hView     handle for view
  @return   1-n, number of editor text rows.
*///-----------------------------------------------------------------------------------------------
unsigned NedViewEditRows(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  return NedViewIsView(pView) ? pView->editRows : 0;
}

/*!------------------------------------------------------------------------------------------------
  Get # of rows on screen

  @param    hView     handle for view
  @return   1-n, number of rows in terminal screen.
*///-----------------------------------------------------------------------------------------------
unsigned NedViewScreenRows(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  return NedViewIsView(pView) ? pView->screenRows : 0;
}

/*!------------------------------------------------------------------------------------------------
  Get # of columns on screen.

  @param    hView     handle for view
  @return   1-n, number of columns in terminal screen.
*///-----------------------------------------------------------------------------------------------
unsigned NedViewScreenCols(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  return NedViewIsView(pView) ? pView->screenCols : 0;
}

/*!------------------------------------------------------------------------------------------------
  Invalidate an editor row so it gets redrawn.

  @param    hView     handle for view
  @param    row       0-n (editRows - 1)
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewInvalidateRow(hNedView_t hView, unsigned row)
{
  sNedView_t     *pView = hView;

  FlyAssert(NedViewIsView(pView));
  if(row >= NedViewEditRows(hView))
    NedLogPrintfEx(NEDLOG_VIEW, "row %ld, editRows %ld\n", row, NedViewEditRows(hView));
  FlyAssert(row < NedViewEditRows(hView));
  pView->pDirtyRows[row] = NEDVIEW_DIRTY;
}

/*!------------------------------------------------------------------------------------------------
  Higher layer invalidating all editor text rows so they will be redraw.

  @param    hView     handle for view
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewInvalidateAll(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  unsigned        row;
  if(NedViewIsView(pView))
  {
    for(row=0; row<pView->editRows; ++row)
      pView->pDirtyRows[row] = NEDVIEW_DIRTY;
  }
}

/*!------------------------------------------------------------------------------------------------
  If redrawing everything, it's a good idea to clear screen to clean up artifacts.

  @param    hView     handle for view
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewCls(hNedView_t hView)
{
  sNedView_t     *pView = hView;
  NedViewPickView(hView);
  NedWinClearScreen(pView->pTheme->text);
}

/*!------------------------------------------------------------------------------------------------
  Flush the physical cursor to editor cursor position.

  @param    hView     handle for view
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewFlushCursor(hNedView_t hView, const sNedFile_t *pFile)
{
  NedViewPickView(hView);
  NedWinFlush();
  NedWinGoto(ROW_EDIT + (pFile->curLine - pFile->topLine), pFile->curCol - pFile->leftCol);
  NedWinFlushCursor();
}

/*!------------------------------------------------------------------------------------------------
  Flush all the screen data, but not the cursor

  @param    hView     handle for view
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewFlushOnly(hNedView_t hView)
{
  (void)hView;
  NedWinFlushAll();
}

/*!------------------------------------------------------------------------------------------------
  Flush window data and cursor to the screen

  @param    hView     handle for view
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewFlushAll(hNedView_t hView)
{
  (void)hView;
  NedWinFlushAll(); 
  NedWinFlushCursor();
}

/*-------------------------------------------------------------------------------------------------
  Draw a line of text from the buffer into the window. Duties:

  1. Draw syntax colors
  2. Draw proper tab width
  3. Draw at left col of line (may be a long line)
  4. Draw selection color

  @ingroup  ned_edit
  @param    hView         handle to the view
  @param    row           0-n, the row in the editor window (not line in file)
  @param    pFile         file, used for leftCol and the syntax state cache
  @param    sPoint        start of line (which may be off-screen to the left)
  @param    pState        syntax state at start of line (e.g. inside a block comment)

  @return   none
-------------------------------------------------------------------------------------------------*/
#define NVDUMP_ADDR_LEN   9     // "00008050 "
#define NVDUMP_BAR_COL    60    // column of the first | bar (0-n)

/*-------------------------------------------------------------------------------------------------
  TRUE if the line at sPoint looks like a hex dump line, e.g.

    00008050  01 02 00 00 00 5f 70 72  69 6e 74 66 00 00 00 00  |....._printf....|

  A binary file is normally shown as a hex dump, but Revert loads the raw bytes back into it, so
  the lines of a binary file are not always dump lines.
-------------------------------------------------------------------------------------------------*/
static bool_t NvIsDumpLine(sNedPoint_t sPoint)
{
  uint8_t     szLine[NVDUMP_BAR_COL + 1];
  long        lineLen;
  sNedPoint_t sLineEnd;
  long        i;

  NedPointLineBeg(&sPoint);
  sLineEnd = sPoint;
  NedPointLineEnd(&sLineEnd);
  lineLen = NedPointDifference(&sPoint, &sLineEnd);
  if(lineLen <= NVDUMP_BAR_COL)
    return FALSE;
  NedPointMemGet(szLine, &sPoint, NVDUMP_BAR_COL + 1);
  for(i = 0; i < NVDUMP_ADDR_LEN - 1; ++i)
  {
    if(!isxdigit(szLine[i]))
      return FALSE;
  }
  return (szLine[NVDUMP_ADDR_LEN - 1] == ' ' && szLine[NVDUMP_ADDR_LEN] == ' ' &&
          szLine[NVDUMP_BAR_COL] == '|') ? TRUE : FALSE;
}

static void NvPrintDumpLine(hNedView_t hView, unsigned row, const sNedFile_t *pFile, sNedPoint_t sPoint);

/*-------------------------------------------------------------------------------------------------
  Display width in columns of the character at sz[i] in a printable string. A width 1 character
  followed by U+FE0F (which may be in the next syntax symbol) is 2 columns.
-------------------------------------------------------------------------------------------------*/
static unsigned NvCharCols(const uint8_t *sz, long i, long len, const sNedSynLine_t *pSynLine)
{
  unsigned  cols = NedUtf8WidthAt(&sz[i], len - i);
  unsigned  n    = NedUtf8CharLen(&sz[i], len - i);
  long      symLen;
  nedSynType_t symType;
  uint8_t   aNext[4];

  if(n == 0)
    n = 1;
  if(cols == 1 && i + n == len && pSynLine != NULL)
  {
    sNedSynLine_t sPeek = *pSynLine;
    if(NedSyntaxLineNext(&sPeek, &symLen, &symType) && symLen > 0)
    {
      if(symLen > 3)
        symLen = 3;
      NedPointMemGet(aNext, &pSynLine->sPoint, symLen);
      if(NedUtf8CharLen(aNext, symLen) == 3 && NedUtf8CharGet(aNext) == 0xfe0f)
        cols = 2;
    }
  }
  return cols;
}

/*-------------------------------------------------------------------------------------------------
  Clip a printable symbol (tabs already expanded, invalid bytes already '.') to the display
  columns [leftCol, rightCol). pDst gets the bytes to print. A wide character that is cut by
  either edge is replaced by spaces for the part of it that is on screen, so columns stay
  aligned. Zero-width characters are kept only if the character before them was printed.

  @param    pDst      output, at least as large as sz
  @param    sz        printable symbol, NUL terminated
  @param    len       length of sz in bytes
  @param    col       display column (0-n) where sz starts
  @param    leftCol   first display column on screen
  @param    rightCol  first display column past the right edge of the screen
  @param    pSynLine  syntax line after this symbol, to peek at the next symbol, or NULL

  @return   length of pDst in bytes
-------------------------------------------------------------------------------------------------*/
static long NvClipSymbol(uint8_t *pDst, const uint8_t *sz, long len, long col, long leftCol,
                         long rightCol, const sNedSynLine_t *pSynLine)
{
  long      i = 0;
  long      out = 0;
  long      visBeg;
  long      visEnd;
  unsigned  n;
  unsigned  cols;
  bool_t    fPrevPrinted = FALSE;

  while(i < len && sz[i] && col < rightCol)
  {
    n = NedUtf8CharLen(&sz[i], len - i);
    if(n == 0)
      n = 1;
    cols = NvCharCols(sz, i, len, pSynLine);

    // zero-width character: print it only if its base character was printed
    if(cols == 0)
    {
      if(fPrevPrinted)
      {
        memcpy(&pDst[out], &sz[i], n);
        out += n;
      }
      i += n;
      continue;
    }

    visBeg = (col < leftCol) ? leftCol : col;
    visEnd = (col + (long)cols > rightCol) ? rightCol : col + (long)cols;
    if(visEnd > visBeg)
    {
      if(visBeg == col && visEnd == col + (long)cols)
      {
        memcpy(&pDst[out], &sz[i], n);
        out += n;
        fPrevPrinted = TRUE;
      }
      else
      {
        // wide character cut by the left or right edge: show spaces instead
        memset(&pDst[out], ' ', visEnd - visBeg);
        out += visEnd - visBeg;
        fPrevPrinted = FALSE;
      }
    }
    else
      fPrevPrinted = FALSE;
    col += cols;
    i   += n;
  }
  pDst[out] = '\0';
  return out;
}

static void NvPrintLine(hNedView_t hView, unsigned row, const sNedFile_t *pFile, sNedPoint_t sPoint,
                        const nedSynState_t *pState)
{
  const sNedView_t   *pView = hView;
  uint8_t             szSymbol[(4 * NEDWIN_MAX_COLS) + NEDCFG_MAX_INDENT + 1];
  uint8_t             szOut[sizeof(szSymbol) + 1];
  uint8_t            *pChar;
  sNedPoint_t         sLineEnd;
  long                lineLen;    // in file characters
  long                lenSymbol;  // in file characters
  long                printLen;   // in screen chars
  long                col;        // in screen chars
  long                tabCols;    // in screen chars
  long                thisCol;    // in screen chars
  long                leftCol;    // 0-n (unlike pFile->leftCol whiuch is 1-n)
  long                i;
  long                symCols;    // in screen chars
  unsigned            nBytes;
  nedSynType_t        symType;
  fflyAttr_t           attr;
  sNedSynLine_t       sSynLine;

  FlyAssert(row < pView->editRows);

  // determine length of line in file characters, not including \n (may be 0 for empty lines)
  sLineEnd = sPoint;
  NedPointLineBeg(&sPoint);
  NedPointLineEnd(&sLineEnd);
  lineLen = NedPointDifference(&sPoint, &sLineEnd);
  leftCol = pFile->leftCol - 1;

  // must always process from the beginning of the line, as a symbol may be partially off left side
  // of screen
  NedWinGoto(ROW_EDIT + row, 0);
  col = 0;
  // binary files are shown as a hex dump, which has its own colors
  if(pFile->fIsBinary && NvIsDumpLine(sPoint))
  {
    NvPrintDumpLine(hView, row, pFile, sPoint);
    return;
  }

  NedSyntaxLineBegin(&sSynLine, pFile->hSyntax, &sPoint, pState);
  while((lineLen > 0) && (col < leftCol + pView->screenCols))
  {
    // get length of symbol (which may be longer than screen width)
    if(!NedSyntaxLineNext(&sSynLine, &lenSymbol, &symType))
      break;

    // get color based on symbol type
    if(symType == NEDSYN_COMMENT)
      attr = pView->pTheme->comment;
    else if(symType == NEDSYN_KEYWORD)
      attr = pView->pTheme->keyword;
    else if(symType == NEDSYN_CONSTANT)
      attr = pView->pTheme->constant;
    else
      attr = pView->pTheme->text;

    printLen = lenSymbol;
    if(printLen > sizeof(szSymbol) - 1)
      printLen = sizeof(szSymbol) - 1;
    NedPointMemGet(szSymbol, &sPoint, printLen);
    szSymbol[printLen] = '\0';

    // process print line (can be larger than file chars in that tabs are expanded)
    // 1. tabs get expanded into spaces
    // 2. unprintables (such as 0x07) and invalid UTF-8 will appear as dots
    // 3. a UTF-8 character (2-4 bytes) is printed as is, and takes 0, 1 or 2 columns
    // printLen is in bytes, thisCol is in screen columns
    pChar = szSymbol;
    thisCol = col;
    for(i = 0; i < printLen && i < sizeof(szSymbol); )
    {
      if(*pChar == '\t')
      {
        // 1. tabs get expanded into spaces
        if(pView->tabSize == 0 || pView->tabSize > NEDCFG_MAX_INDENT)
        {
          NedLogPrintf("pView->tabSize %ld\n", pView->tabSize);
        }
        FlyAssert(pView->tabSize && pView->tabSize <= NEDCFG_MAX_INDENT);
        tabCols = pView->tabSize - (thisCol % pView->tabSize);

        if(tabCols > 1)
        {
          if(i + tabCols > (sizeof(szSymbol) - 1))
            tabCols = (sizeof(szSymbol) - 1) - i;
          memmove(pChar + tabCols, pChar + 1, printLen - i);  // includes terminating '\0'
        }
        memset(pChar, ' ', tabCols);
        pChar     += tabCols;
        thisCol   += tabCols;
        printLen  += tabCols - 1;   // tab char took 1 space, plus expanded
        i         += tabCols;
      }

      // 3. UTF-8 character, 0, 1 or 2 columns
      else if(*pChar >= 0x80 && (nBytes = NedUtf8CharLen(pChar, printLen - i)) > 1)
      {
        thisCol += NvCharCols(pChar, 0, printLen - i, &sSynLine);
        pChar   += nBytes;
        i       += nBytes;
      }

      // single character (not tab), possibly replace unprintables
      else
      {
        // 2. unprintables (such as 0x01) will appear as dots
        if(*pChar < ' ' || *pChar > '~')
          *pChar = '.';
        ++pChar;
        ++i;
        ++thisCol;
      }
    }
    szSymbol[printLen] = '\0';
    symCols = thisCol - col;

    // ignore anything off screen
    if((col + symCols > leftCol) && (col < leftCol + pView->screenCols))
    {
      // clip to the columns on screen, replacing wide characters cut by an edge with spaces
      printLen = NvClipSymbol(szOut, szSymbol, printLen, col, leftCol, leftCol + pView->screenCols,
                              &sSynLine);

      NedLogPrintfEx(NEDLOG_VIEW, "col %ld, leftCol %ld, lenSymbol %ld, printLen %ld, lineLen %ld, symType %u, '%s'\n",
        col, leftCol, lenSymbol, printLen, lineLen, symType, (char *)szOut);
      NedWinSetAttr(attr);
      if(col > leftCol)
        NedWinGoto(ROW_EDIT + row, col - leftCol);
      NedWinPuts((char *)szOut);
    }

    // advance to next symbol
    NedPointCharAdvance(&sPoint, lenSymbol);
    lineLen -= lenSymbol;
    col     += symCols;
  }

  // clear the rest of the line in normal text attribute
  NedWinSetAttr(pView->pTheme->text);
  NedWinClearEol();
}

/*-------------------------------------------------------------------------------------------------
  Draw one line of a binary file's hex dump, which looks like:

    00008050  01 02 00 00 00 5f 70 72  69 6e 74 66 00 00 00 00  |....._printf....|

  The address (e.g. 00008050) is in the constant (numeric) color, the hex bytes and the | bars are
  in the normal text color, and the decoded text between the | bars is in the comment color. The
  normal syntax tokenizer is not used, as it would color the hex bytes as numbers or keywords.
-------------------------------------------------------------------------------------------------*/
static void NvPrintDumpLine(hNedView_t hView, unsigned row, const sNedFile_t *pFile, sNedPoint_t sPoint)
{
  const sNedView_t   *pView = hView;
  uint8_t             szLine[NEDWIN_MAX_COLS + NEDCFG_MAX_INDENT + 1];
  sNedPoint_t         sLineEnd;
  long                lineLen;
  long                leftCol = pFile->leftCol - 1;
  long                barEnd;
  long                i;
  long                runBeg;
  long                visBeg;
  long                visEnd;
  fflyAttr_t          attr;
  fflyAttr_t          runAttr;

  NedPointLineBeg(&sPoint);
  sLineEnd = sPoint;
  NedPointLineEnd(&sLineEnd);
  lineLen = NedPointDifference(&sPoint, &sLineEnd);
  if(lineLen > (long)sizeof(szLine) - 1)
    lineLen = sizeof(szLine) - 1;
  if(lineLen > 0)
    NedPointMemGet(szLine, &sPoint, lineLen);

  // the closing | bar is the last | on the line (the decoded text may contain | too)
  barEnd = lineLen - 1;
  while(barEnd > NVDUMP_BAR_COL && szLine[barEnd] != '|')
    --barEnd;

  NedWinGoto(ROW_EDIT + row, 0);
  runBeg  = 0;
  runAttr = pView->pTheme->constant;
  for(i = 0; i <= lineLen; ++i)
  {
    // color of character i
    if(i < NVDUMP_ADDR_LEN)
      attr = pView->pTheme->constant;
    else if(i > NVDUMP_BAR_COL && i < barEnd)
      attr = pView->pTheme->comment;
    else
      attr = pView->pTheme->text;

    // end of a run of one color, or end of line: print the part that is on screen
    if(i == lineLen || attr != runAttr)
    {
      visBeg = (runBeg < leftCol) ? leftCol : runBeg;
      visEnd = (i > leftCol + pView->screenCols) ? leftCol + pView->screenCols : i;
      if(visEnd > visBeg)
      {
        NedWinSetAttr(runAttr);
        NedWinPrintf("%.*s", (int)(visEnd - visBeg), &szLine[visBeg]);
      }
      runBeg  = i;
      runAttr = attr;
    }
  }

  // clear the rest of the line in normal text attribute
  NedWinSetAttr(pView->pTheme->text);
  NedWinClearEol();
}

/*!------------------------------------------------------------------------------------------------
  Get the actual column of the point. Understands tabs for the current file .ext

  @ingroup  ned_edit
  @param    pPoint           Some point in the file

  @return   1-n (index)
*///-----------------------------------------------------------------------------------------------
long NvColGet(const sNedPoint_t *pPoint, unsigned tabSize)
{
  sNedPoint_t   pt;
  long          col = 0;
  long          nBytes;
  unsigned      len;
  nedChar_t     c;

  // start at beginning of line, even if off screen
  pt = *pPoint;
  NedPointLineBeg(&pt);
  nBytes = NedPointDifference(&pt, pPoint);

  // each character is 0, 1 or 2 columns, depending on its UTF-8 display width
  while(nBytes > 0)
  {
    // tab expands to 1-n columns, depeding on start column
    c = NedPointCharGet(&pt);
    if(c == '\t')
      col += tabSize - (col % tabSize);
    else
    {
      uint8_t   aData[8];

      NedPointMemGet(aData, &pt, sizeof(aData));
      col += NedUtf8WidthAt(aData, sizeof(aData));
    }
    len = NedPointCharLen(&pt);
    if(len == 0)
      break;
    NedPointCharAdvance(&pt, len);
    nBytes -= len;
  }

  return col + 1; // file columns are 1 based
}

/*-------------------------------------------------------------------------------------------------
  Highlight all selected rows on screen. Assumes all pFile parameters are correct.

  Since cursor is always on screen, at least some part of the selection is on screen.

  parameters:
  hView     handle for view
  pFile     file with potential selection in it

  returns TRUE if part of this line has a visible selection, FALSE if not.
-------------------------------------------------------------------------------------------------*/
static void NvHighlightSelected(hNedView_t hView, const sNedFile_t *pFile)
{
  sNedView_t   *pView = hView;
  long          selLine;
  long          selCol;
  long          topLine;
  long          botLine;
  long          topCol;
  long          botCol;
  long          left;
  long          right;
  long          screenRight;
  long          line;
  bool_t        fTopOffScreen;
  bool_t        fBotOffScreen;

  if(pFile->fInSelect)
  {
    // cursor may be before or after select point
    selLine = NedPointLineGet(&pFile->sSelect, NULL);
    selCol  = NvColGet(&pFile->sSelect, pFile->tabSize);  // make selCol tab aware
    NedLogPrintfEx(NEDLOG_VIEW, "  selLine %ld, selCol %ld, curLine %ld, curCol %ld\n",
      selLine, selCol, pFile->curLine, pFile->curCol);

    // of cursor is same as select point, do nothing
    if((selLine != pFile->curLine) || (selCol != pFile->curCol))
    {
      // if select point is after cursor, then top is cursor, bottom is select point
      if(selLine > pFile->curLine || ((selLine == pFile->curLine) && (selCol > pFile->curCol)))
      {
        topLine = pFile->curLine;
        topCol  = pFile->curCol;
        botLine = selLine;
        botCol  = selCol;
      }

      // top is select point, bottom is cursor
      else
      {
        topLine = selLine;
        topCol  = selCol;
        botLine = pFile->curLine;
        botCol  = pFile->curCol;
      }

      // display file coordinates for selection
      NedLogPrintfEx(NEDLOG_VIEW, "  topLine %ld, topCol %ld, botLine %ld, botCol %ld\n", topLine, topCol, botLine, botCol);

      // limit to lines/cols on screen
      screenRight = pFile->leftCol + NedViewScreenCols(hView);
      fTopOffScreen = FALSE;
      if(topLine < pFile->topLine)
      {
        topLine = pFile->topLine;
        fTopOffScreen = TRUE;
      }
      fBotOffScreen = FALSE;
      if(botLine > pFile->topLine + NedViewEditRows(hView) - 1)
      {
        botLine = pFile->topLine + NedViewEditRows(hView) - 1;
        fBotOffScreen = TRUE;
      }

      // highlight each line
      for(line = topLine; line <= botLine; ++line)
      {
        // left could be off screen to the left or right
        left = pFile->leftCol;
        if(!fTopOffScreen && line == topLine)
        {
          // no highlight this line, as top is off screen to the right
          if(topCol >= screenRight)
            continue;

          // top be on-screen, someplace in the middle
          else if(topCol > pFile->leftCol)
            left = topCol;
        }

        right = screenRight - 1;
        if(!fBotOffScreen && line == botLine)
        {
          // no highlight this line, as bottom is off screen to the left
          if(botCol < pFile->leftCol)
            continue;

          else if(botCol < screenRight)
            right = botCol;
        }

        NedLogPrintfEx(NEDLOG_VIEW, "  left %ld, right %ld, line %ld\n", left, right, line);
        FlyAssert(left <= right);
        NedWinAttrFillPart(ROW_EDIT + (winPos_t)(line - pFile->topLine), (winPos_t)(left - pFile->leftCol),
          1, (right + 1) - left, pView->pTheme->textHighlight);
      }
    }
  }
}

/*!------------------------------------------------------------------------------------------------
  Invalidate all rows that are part of the selection. Assumes all pFile parameters are correct.

  @ingroup  ned_view
  @param    hView     handle for view
  @param    pFile     editor file

  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewInvalidateSelected(hNedView_t hView, const sNedFile_t *pFile)
{
  long          selLine;
  long          topLine;
  long          botLine;

  if(pFile->fInSelect)
  {
    selLine = NedPointLineGet(&pFile->sSelect, NULL);
    NedLogPrintfEx(NEDLOG_VIEW, "NedViewInvalidateSelected(curLine %ld, selLine %ld, topLine %ld, editRows %ld)\n",
      pFile->curLine, selLine, pFile->topLine, NedViewEditRows(hView));

    if(selLine > pFile->curLine)
    {
      topLine = pFile->curLine;
      botLine = selLine;
    }
    else
    {
      topLine = selLine;
      botLine = pFile->curLine;
    }
    // NedLogPrintfEx(NEDLOG_VIEW, "B4: topLine %ld, botLine %ld, ", topLine, botLine);
    if(topLine < pFile->topLine)
      topLine = pFile->topLine;
    if(botLine > pFile->topLine + (NedViewEditRows(hView) - 1))
      botLine = pFile->topLine + NedViewEditRows(hView) - 1;
    // NedLogPrintfEx(NEDLOG_VIEW, "AFTER: topLine %ld, botLine %ld\n", topLine, botLine);

    while(topLine <= botLine)
    {
      NedViewInvalidateRow(hView, topLine - pFile->topLine);
      ++topLine;
    }
  }
}

/*!------------------------------------------------------------------------------------------------
  If redrawing everything, it's a good idea to clear screen to clean up artifacts.

  @ingroup  ned_view
  @param    hView     handle for view

  @return   none
*///-----------------------------------------------------------------------------------------------
// language used to color a binary file's raw bytes after Revert, see NedViewDraw()
static sNedLanguage_t sBinLang;

void NedViewDraw(hNedView_t hView, const sNedFile_t *pFile)
{
  const sNedLanguage_t   *pLang;
  sNedView_t             *pView = hView;
  sNedPoint_t             sLine;
  sNedPoint_t             sNext;
  nedSynState_t           state;
  nedSynState_t           stateNext;
  unsigned                row;

  NedLogPrintfEx(NEDLOG_VIEW, "NedViewDraw(%s)  pFile->topLine %ld, curLine %ld, curCol %ld, leftCol %ld, fInSelect %u\n", 
      NedFileNameOnly(pFile), pFile->topLine, pFile->curLine, pFile->curCol, pFile->leftCol, pFile->fInSelect);

  NedViewPickView(hView);

  // start at topline, getting the syntax state there (e.g. in a block comment that began above)
  pLang = NedLangGet(NedFilePath(pFile));

  // a binary file reverted to its raw bytes is colored by line, as it was before block comments
  if(pFile->fIsBinary)
  {
    sBinLang = *pLang;
    sBinLang.aszBlockComments = NULL;
    pLang = &sBinLang;
  }
  NedSyntaxStateAtLine(pFile->hSyntax, pLang, pFile->topLine, &sLine, &state);

  row = 0;
  pView->tabSize = pFile->tabSize;
  while(row < pView->editRows)
  {
    // state at start of next line
    sNext     = sLine;
    stateNext = state;
    NedSyntaxLineScan(pFile->hSyntax, &sNext, &stateNext);

    // print the line if invalidated, or if an edit above changed its syntax state
    if(pView->pDirtyRows[row] == NEDVIEW_DIRTY || !NedSyntaxStateIsSame(&pView->pRowState[row], &state))
    {
      NvPrintLine(hView, row, pFile, sLine, &state);
      pView->pDirtyRows[row] = NEDVIEW_CLEAN;
      pView->pRowState[row]  = state;
    }
    ++row;
    state = stateNext;
    if(!NedPointLineNext(&sLine))   // if we hit end of file, then move on to blank llines
      break;
  }

  // clear any lines past end of file
  while(row < pView->editRows)
  {
    if(pView->pDirtyRows[row] == NEDVIEW_DIRTY)
    {
      NedWinGoto(ROW_EDIT + row, 0);
      NedWinClearEol();
      pView->pDirtyRows[row] = NEDVIEW_CLEAN;
    }
    ++row;
  }

  // highlight any lines that are selected
  NvHighlightSelected(hView, pFile);
}

/*!------------------------------------------------------------------------------------------------
  Shut down windowing system

  @ingroup  ned_view
  @param    hView     handle for view

  @return   none
*///-----------------------------------------------------------------------------------------------
void NedViewShutdown(void)
{
  NedWinClearScreen(FLYATTR_RESET);
}
