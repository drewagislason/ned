/*!************************************************************************************************
  @file NedSyntax.h

  @brief Syntax state for colorization: block comments, dead preprocessor code, Markdown fences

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

  Each file has one syntax cache (hNedSyntax_t). The cache knows the lexer state at the start of
  line 1 and every NEDSYN_CHECKPOINT_LINES lines after that. To draw the screen, NedView asks for
  the state at the top line, then carries the state line to line.

  Above the screen only a fast skip scanner runs. It tracks block comments, strings, line
  comments, dead #if code and Markdown fences, and skips to the next interesting character. Full
  tokenizing (keywords, numbers, strings) only happens on visible lines.

  Any change to a buffer chain (insert, delete, paste, load, clear) calls the NedBuffer edit hook,
  which drops the checkpoints after the change. Nothing is rescanned until it is drawn.

  @defgroup ned_syntax  The API for syntax state and tokenizing
*///***********************************************************************************************
#ifndef NED_SYNTAX_H
#define NED_SYNTAX_H
#include "Ned.h"
#include "NedBuffer.h"
#include "NedPoint.h"
#include "NedLanguage.h"

#define NEDSYN_CHECKPOINT_LINES   256   // lines between cached checkpoints
#define NEDSYN_MAX_SPANS          64    // max comment spans recorded per visible line
#define NEDSYN_PP_MAX_DEPTH       16    // max tracked #if nesting (2 bits each in ppStack)

/*!
  Lexer state at the start (or end) of a line. All zeros means plain code. Compare two states with
  NedSyntaxStateIsSame(). Fields are private to NedSyntax.c.

  If inside a Markdown fence with a known language, block, nest and the pp fields are the state of
  that inner language.
*///
typedef struct
{
  uint32_t    ppStack;      // 2 bits per tracked #if level, see NedSyntax.c
  uint8_t     block;        // block comment pair index + 1, 0 if not in a block comment
  uint8_t     nest;         // block comment nest depth (1-n) when nestComments is TRUE
  uint8_t     fence;        // 0 = not in fence, 1 = fence with no or unknown language, 2+ = lang + 2
  uint8_t     ppDepth;      // number of levels in ppStack (0-NEDSYN_PP_MAX_DEPTH)
  uint8_t     ppDeadNest;   // nested #if levels inside a dead branch
  uint8_t     ppOverflow;   // #if levels past NEDSYN_PP_MAX_DEPTH (not tracked)
  uint8_t     reserved[2];  // always 0, keeps the structure free of padding
} nedSynState_t;

/*!
  Symbol types returned by the line iterator. Each maps to a theme color in NedView.
*///
typedef enum
{
  NEDSYN_COMMENT,       // line comment, block comment, dead #if code, Markdown fence
  NEDSYN_KEYWORD,       // from aszKeywords
  NEDSYN_CONSTANT,      // number or string
  NEDSYN_TEXT           // everything else
} nedSynType_t;

typedef void *hNedSyntax_t;   // per-file state cache, see NedSyntaxNew()

/*!
  Iterator over the symbols of one visible line. Filled in by NedSyntaxLineBegin(). The fields are
  private, except pLang (the language used for this line, which differs from the file language
  inside a Markdown fence) and stateEnd (the state at the start of the next line).
*///
typedef struct
{
  const sNedLanguage_t   *pLang;                        // language for non-comment text
  nedSynState_t           stateEnd;                     // state at end of line
  sNedPoint_t             sPoint;                       // next symbol
  long                    offset;                       // offset of next symbol in line
  long                    lineLen;                      // line length, not including '\n'
  unsigned                numSpans;                     // comment spans in this line
  unsigned                iSpan;                        // next span to look at
  long                    aSpanBeg[NEDSYN_MAX_SPANS];   // offset of comment span start
  long                    aSpanEnd[NEDSYN_MAX_SPANS];   // offset just past comment span
} sNedSynLine_t;

/*!------------------------------------------------------------------------------------------------
  Create an empty state cache for one buffer chain (one file). The first cache created also
  installs the NedBuffer edit hook.

  @param    pBufHead  head of the file's buffer chain
  @return   handle to cache, or NULL if out of memory
*///-----------------------------------------------------------------------------------------------
hNedSyntax_t    NedSyntaxNew          (sNedBuffer_t *pBufHead);

/*!------------------------------------------------------------------------------------------------
  Free a state cache. Safe to call with NULL.

  @param    hSyntax   handle from NedSyntaxNew(), or NULL
  @return   none
*///-----------------------------------------------------------------------------------------------
void            NedSyntaxFree         (hNedSyntax_t hSyntax);

/*!------------------------------------------------------------------------------------------------
  The file changed at byte position pos. Drops every checkpoint whose line starts after pos. Called
  by the NedBuffer edit hook, so callers rarely need it. Never scans.

  @param    hSyntax   handle from NedSyntaxNew(), or NULL (ignored)
  @param    pos       byte offset of the lowest changed byte (0-n)
  @return   none
*///-----------------------------------------------------------------------------------------------
void            NedSyntaxInvalidate   (hNedSyntax_t hSyntax, long pos);

/*!------------------------------------------------------------------------------------------------
  Get the state at the start of a line. Starts from the nearest valid checkpoint at or above the
  line, scans forward with the fast scanner and saves new checkpoints on the way. Resets the cache
  if pLang (or its comment settings) changed since the last call.

  @param    hSyntax   handle from NedSyntaxNew()
  @param    pLang     language of the file
  @param    line      line 1-n (clipped to the last line)
  @param    pLineBeg  returned: point at the start of that line
  @param    pState    returned: state at the start of that line
  @return   actual line (1-n), smaller than line if the file is shorter
*///-----------------------------------------------------------------------------------------------
long            NedSyntaxStateAtLine  (hNedSyntax_t hSyntax, const sNedLanguage_t *pLang, long line,
                                       sNedPoint_t *pLineBeg, nedSynState_t *pState);

/*!------------------------------------------------------------------------------------------------
  Fast scan of one whole line. Uses the language from the last NedSyntaxStateAtLine().

  @param    hSyntax   handle from NedSyntaxNew()
  @param    pPoint    in: start of line, out: start of next line (or end of file)
  @param    pState    in: state at start of line, out: state at start of next line
  @return   TRUE if there is a next line, FALSE if the line ended at end of file
*///-----------------------------------------------------------------------------------------------
bool_t          NedSyntaxLineScan     (hNedSyntax_t hSyntax, sNedPoint_t *pPoint, nedSynState_t *pState);

/*!------------------------------------------------------------------------------------------------
  Start iterating over the symbols of a visible line. Finds the comment spans of the whole line
  (even past the right edge of the screen) and the state at the end of the line.

  @param    pLine     iterator to fill in
  @param    hSyntax   handle from NedSyntaxNew(), after NedSyntaxStateAtLine()
  @param    pLineBeg  start of line
  @param    pState    state at start of line
  @return   none
*///-----------------------------------------------------------------------------------------------
void            NedSyntaxLineBegin    (sNedSynLine_t *pLine, hNedSyntax_t hSyntax,
                                       const sNedPoint_t *pLineBeg, const nedSynState_t *pState);

/*!------------------------------------------------------------------------------------------------
  Get the next symbol on the line. Comment spans come back whole. Other text is split into
  keywords, numbers, strings and plain text, never crossing into a comment span.

  @param    pLine     iterator from NedSyntaxLineBegin()
  @param    pLen      returned: length of symbol in file chars (1-n)
  @param    pType     returned: symbol type (color)
  @return   TRUE if a symbol was returned, FALSE at end of line
*///-----------------------------------------------------------------------------------------------
bool_t          NedSyntaxLineNext     (sNedSynLine_t *pLine, long *pLen, nedSynType_t *pType);

/*!------------------------------------------------------------------------------------------------
  Compare two states.

  @param    pState1   a state
  @param    pState2   another state
  @return   TRUE if the same
*///-----------------------------------------------------------------------------------------------
bool_t          NedSyntaxStateIsSame  (const nedSynState_t *pState1, const nedSynState_t *pState2);

/*!------------------------------------------------------------------------------------------------
  Is this state inside a comment, dead #if code or a Markdown fence?

  @param    pState    a state
  @return   TRUE if the next character would be colored as a comment
*///-----------------------------------------------------------------------------------------------
bool_t          NedSyntaxStateIsComment(const nedSynState_t *pState);

#endif // NED_SYNTAX_H
