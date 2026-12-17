/*!************************************************************************************************
  @file NedSyntax.c

  @brief  Syntax state for colorization: block comments, dead preprocessor code, Markdown fences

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

  @defgroup ned_syntax  The API for syntax state and tokenizing

  How a line is colored:

  1. The fast scanner (NsyScanLine) finds the comment spans of the line and the state at its end.
     It knows about block comments, line comments, strings (only so markers inside them are
     ignored), dead #if code and Markdown fences. It skips to the next interesting character.
  2. Text outside the comment spans is split into keywords, numbers, strings and plain text by
     NsyNextSymbol(). Symbols never cross into a comment span.

  Language data (see NedLanguage.c):

  - aszBlockComments is pairs of open/close markers. A leading '^' means the marker only counts at
    the start of a line, after optional whitespace (e.g. Ruby "^=begin").
  - The opener "#if 0" turns on C preprocessor tracking: #if 0, #if 1, #elif 0, #elif 1, #else,
    #endif. Dead branches are comment colored. Other conditions are live and not tracked.
  - The opener "^" + three backticks is a Markdown fence. A fence naming a known language (e.g. c,
    python, bash) is colored with that language's rules. Otherwise the fence is comment colored.
  - fNestComments allows block comments to nest (Rust, Swift).

  @ingroup  ned_syntax

*///***********************************************************************************************
#include <ctype.h>
#include "Ned.h"
#include "NedUtilStr.h"
#include "NedSyntax.h"

#define NEDSYN_SANCHK       14141U      // sanity check
#define NSY_MAX_PAIRS       8           // max block comment pairs per language
#define NSY_MAX_LINECMTS    4           // max line comment markers per language
#define NSY_MAX_INFO        32          // max chars in Markdown fence info string
#define NSY_FENCE           "```"       // Markdown fence

// codes for each level in nedSynState_t ppStack
#define NSY_PP_UNTRACKED    0           // condition not 0 or 1: all branches live
#define NSY_PP_LIVE         1           // this branch live, later #else/#elif branches dead
#define NSY_PP_DEAD_WAIT    2           // this branch dead, a later #else or #elif may be live
#define NSY_PP_DEAD_DONE    3           // a branch was taken already: the rest are dead

// preprocessor directives we care about
typedef enum
{
  NSY_PP_NONE = 0,
  NSY_PP_IF,                            // #if, #ifdef, #ifndef
  NSY_PP_ELIF,
  NSY_PP_ELSE,
  NSY_PP_ENDIF
} nsyPpKind_t;

typedef struct
{
  const char         *szMark;           // marker text, without the leading '^'
  unsigned            len;              // strlen(szMark)
  bool_t              fBol;             // only at start of line (after optional whitespace)
} sNsyMark_t;

// a language, compiled for fast scanning
typedef struct
{
  const sNedLanguage_t *pLang;          // the language
  const char        **aszBlockSig;      // signature: if these change, recompile
  const char        **aszLineSig;
  bool_t              fNestSig;
  unsigned            numPairs;
  sNsyMark_t          aOpen[NSY_MAX_PAIRS];
  sNsyMark_t          aClose[NSY_MAX_PAIRS];
  unsigned            numLineCmts;
  sNsyMark_t          aLineCmt[NSY_MAX_LINECMTS];
  bool_t              fNest;            // block comments nest
  bool_t              fPreproc;         // track #if 0 / #if 1
  bool_t              fFence;           // Markdown fences
  bool_t              fBolOpen;         // at least one opener is start of line only
  const char         *szQuotes;         // string delimiters
  uint8_t             aNormal[256];     // stop chars outside a block: openers, line comments, quotes
  uint8_t             aBlock[NSY_MAX_PAIRS][256];  // stop chars inside each block
} sNsyLang_t;

typedef struct
{
  long                line;             // 1-n
  long                pos;              // byte offset of start of line
  nedSynState_t       state;            // state at start of line
} sNsyCheckpoint_t;

typedef struct sNsyCache
{
  unsigned            sanchk;
  struct sNsyCache   *pNext;            // list of all caches, for the buffer edit hook
  sNedBuffer_t       *pBufHead;         // the file
  bool_t              fCompiled;        // sMain is valid
  sNsyLang_t          sMain;            // the file language
  sNsyLang_t         *apInner[NEDCFG_MAX_LANG];  // fence languages, compiled when needed
  unsigned            numCk;            // valid checkpoints, always at least 1 (line 1)
  unsigned            maxCk;            // allocated checkpoints
  sNsyCheckpoint_t   *aCk;
} sNsyCache_t;

// a position in a buffer chain (like a point, but without the checks, for speed)
typedef struct
{
  const sNedBuffer_t *pBuf;
  unsigned            off;
} sNsyPos_t;

static sNsyCache_t   *m_pCacheList;
static uint8_t        m_aEol[256];      // only '\n'

/*-------------------------------------------------------------------------------------------------
  Normalize position so off < pBuf->len, except at end of file
-------------------------------------------------------------------------------------------------*/
static void NsyPosNorm(sNsyPos_t *pPos)
{
  while(pPos->off >= pPos->pBuf->len && pPos->pBuf->pNext)
  {
    pPos->off -= pPos->pBuf->len;
    pPos->pBuf = pPos->pBuf->pNext;
  }
  if(pPos->off > pPos->pBuf->len)
    pPos->off = pPos->pBuf->len;
}

/*-------------------------------------------------------------------------------------------------
  Return byte i bytes past the position, or -1 if past end of file
-------------------------------------------------------------------------------------------------*/
static int NsyPeek(const sNsyPos_t *pPos, unsigned i)
{
  const sNedBuffer_t *pBuf  = pPos->pBuf;
  unsigned            off   = pPos->off + i;

  while(off >= pBuf->len)
  {
    off -= pBuf->len;
    pBuf = pBuf->pNext;
    if(pBuf == NULL)
      return -1;
  }
  return pBuf->aData[off];
}

/*-------------------------------------------------------------------------------------------------
  Advance the position n bytes (stops at end of file)
-------------------------------------------------------------------------------------------------*/
static void NsyAdvance(sNsyPos_t *pPos, unsigned n)
{
  pPos->off += n;
  NsyPosNorm(pPos);
}

/*-------------------------------------------------------------------------------------------------
  Does the marker match i bytes past the position?
-------------------------------------------------------------------------------------------------*/
static bool_t NsyMatch(const sNsyPos_t *pPos, unsigned i, const sNsyMark_t *pMark)
{
  unsigned    j;

  if(pPos->off + i + pMark->len <= pPos->pBuf->len)
    return (memcmp(&pPos->pBuf->aData[pPos->off + i], pMark->szMark, pMark->len) == 0) ? TRUE : FALSE;

  for(j = 0; j < pMark->len; ++j)
  {
    if(NsyPeek(pPos, i + j) != (uint8_t)pMark->szMark[j])
      return FALSE;
  }
  return TRUE;
}

/*-------------------------------------------------------------------------------------------------
  Skip bytes until one is found in aStop[] (or end of file). Returns # of bytes skipped.
-------------------------------------------------------------------------------------------------*/
static long NsySkip(sNsyPos_t *pPos, const uint8_t *aStop)
{
  const uint8_t  *p;
  const uint8_t  *pBeg;
  const uint8_t  *pEnd;
  long            n = 0;

  while(1)
  {
    pBeg  = &pPos->pBuf->aData[pPos->off];
    pEnd  = &pPos->pBuf->aData[pPos->pBuf->len];
    p     = pBeg;
    while(p < pEnd && !aStop[*p])
      ++p;
    n         += (long)(p - pBeg);
    pPos->off += (unsigned)(p - pBeg);
    if(p < pEnd || pPos->pBuf->pNext == NULL)
      break;
    pPos->pBuf  = pPos->pBuf->pNext;
    pPos->off   = 0;
  }
  return n;
}

/*-------------------------------------------------------------------------------------------------
  Count spaces and tabs i bytes past the position
-------------------------------------------------------------------------------------------------*/
static unsigned NsyWhite(const sNsyPos_t *pPos, unsigned i)
{
  int       c;
  unsigned  n = 0;

  while(1)
  {
    c = NsyPeek(pPos, i + n);
    if(c != ' ' && c != '\t')
      break;
    ++n;
  }
  return n;
}

/*-------------------------------------------------------------------------------------------------
  Length of a string starting at the position (which is on a quote), including both quotes. Strings
  must end on the same line. Returns 0 if not a string.
-------------------------------------------------------------------------------------------------*/
static unsigned NsyStrLen(const sNsyPos_t *pPos, int quote)
{
  unsigned  i = 1;
  int       c;

  while(1)
  {
    c = NsyPeek(pPos, i);
    if(c < 0 || c == '\n')
      return 0;
    if(c == '\\')
    {
      c = NsyPeek(pPos, i + 1);
      if(c < 0 || c == '\n')
        return 0;
      i += 2;
    }
    else if(c == quote)
      return i + 1;
    else
      ++i;
  }
}

/*-------------------------------------------------------------------------------------------------
  Fill in a marker from a language string. Returns FALSE if the string is empty.
-------------------------------------------------------------------------------------------------*/
static bool_t NsyMarkSet(sNsyMark_t *pMark, const char *sz)
{
  pMark->fBol = FALSE;
  if(*sz == '^')
  {
    pMark->fBol = TRUE;
    ++sz;
  }
  pMark->szMark = sz;
  pMark->len    = (unsigned)strlen(sz);
  return pMark->len ? TRUE : FALSE;
}

/*-------------------------------------------------------------------------------------------------
  Compile a language for fast scanning
-------------------------------------------------------------------------------------------------*/
static void NsyLangCompile(sNsyLang_t *pL, const sNedLanguage_t *pLang)
{
  const char  **asz;
  const char   *psz;
  const char   *szOpen;
  unsigned      i;
  unsigned      k;

  memset(pL, 0, sizeof(*pL));
  pL->pLang       = pLang;
  pL->aszBlockSig = pLang->aszBlockComments;
  pL->aszLineSig  = pLang->aszLineComments;
  pL->fNestSig    = pLang->fNestComments;
  pL->fNest       = pLang->fNestComments;
  pL->szQuotes    = NedLangIsTxt(pLang) ? "\"`" : "'\"`";

  // block comment pairs, plus the special "#if 0" and Markdown fence pairs
  asz = pLang->aszBlockComments;
  for(i = 0; asz && asz[i] && asz[i + 1]; i += 2)
  {
    szOpen = asz[i];
    if(strcmp(szOpen, "#if 0") == 0)
      pL->fPreproc = TRUE;
    else if(strcmp((*szOpen == '^') ? szOpen + 1 : szOpen, NSY_FENCE) == 0)
      pL->fFence = TRUE;
    else if(pL->numPairs < NSY_MAX_PAIRS)
    {
      if(NsyMarkSet(&pL->aOpen[pL->numPairs], asz[i]) && NsyMarkSet(&pL->aClose[pL->numPairs], asz[i + 1]))
      {
        if(pL->aOpen[pL->numPairs].fBol)
          pL->fBolOpen = TRUE;
        ++pL->numPairs;
      }
    }
  }

  // line comments
  asz = pLang->aszLineComments;
  for(i = 0; asz && asz[i] && pL->numLineCmts < NSY_MAX_LINECMTS; ++i)
  {
    if(NsyMarkSet(&pL->aLineCmt[pL->numLineCmts], asz[i]) && !pL->aLineCmt[pL->numLineCmts].fBol)
      ++pL->numLineCmts;
  }

  // stop characters outside of a block comment
  pL->aNormal['\n'] = 1;
  for(k = 0; k < pL->numPairs; ++k)
  {
    if(!pL->aOpen[k].fBol)
      pL->aNormal[(uint8_t)pL->aOpen[k].szMark[0]] = 1;
  }
  for(k = 0; k < pL->numLineCmts; ++k)
    pL->aNormal[(uint8_t)pL->aLineCmt[k].szMark[0]] = 1;
  for(psz = pL->szQuotes; *psz; ++psz)
    pL->aNormal[(uint8_t)*psz] = 1;

  // stop characters inside each block comment
  for(k = 0; k < pL->numPairs; ++k)
  {
    pL->aBlock[k]['\n'] = 1;
    if(!pL->aClose[k].fBol)
      pL->aBlock[k][(uint8_t)pL->aClose[k].szMark[0]] = 1;
    if(pL->fNest && !pL->aOpen[k].fBol)
      pL->aBlock[k][(uint8_t)pL->aOpen[k].szMark[0]] = 1;
  }
}

/*-------------------------------------------------------------------------------------------------
  Has the language (or its comment settings) changed since compiled?
-------------------------------------------------------------------------------------------------*/
static bool_t NsyLangChanged(const sNsyLang_t *pL, const sNedLanguage_t *pLang)
{
  if(pL->pLang != pLang || pL->aszBlockSig != pLang->aszBlockComments ||
     pL->aszLineSig != pLang->aszLineComments || pL->fNestSig != pLang->fNestComments)
  {
    return TRUE;
  }
  return FALSE;
}

/*-------------------------------------------------------------------------------------------------
  Free the compiled fence languages
-------------------------------------------------------------------------------------------------*/
static void NsyInnerFree(sNsyCache_t *pCache)
{
  unsigned  i;

  for(i = 0; i < NumElements(pCache->apInner); ++i)
  {
    if(pCache->apInner[i])
    {
      free(pCache->apInner[i]);
      pCache->apInner[i] = NULL;
    }
  }
}

/*-------------------------------------------------------------------------------------------------
  Get the compiled fence language by index (see NedLangGetIndexed()). Falls back to the main
  language if out of memory.
-------------------------------------------------------------------------------------------------*/
static const sNsyLang_t *NsyInnerLang(sNsyCache_t *pCache, unsigned index)
{
  const sNedLanguage_t   *pLang;

  pLang = NedLangGetIndexed(index);
  if(index >= NumElements(pCache->apInner) || pLang == NULL)
    return &pCache->sMain;

  if(pCache->apInner[index] && NsyLangChanged(pCache->apInner[index], pLang))
  {
    free(pCache->apInner[index]);
    pCache->apInner[index] = NULL;
  }
  if(pCache->apInner[index] == NULL)
  {
    pCache->apInner[index] = malloc(sizeof(sNsyLang_t));
    if(pCache->apInner[index] == NULL)
      return &pCache->sMain;
    NsyLangCompile(pCache->apInner[index], pLang);
  }
  return pCache->apInner[index];
}

/*-------------------------------------------------------------------------------------------------
  Find a language from a Markdown fence info string like "c", "python" or "bash". Matches a
  language name (case insensitive), a file extension, or "make". Returns index or -1.
-------------------------------------------------------------------------------------------------*/
static int NsyLangFromInfo(const char *szInfo)
{
  char                    szName[NSY_MAX_INFO + 4];
  const sNedLanguage_t   *pLang = NULL;
  const sNedLanguage_t   *pThis;
  size_t                  len   = strlen(szInfo);
  unsigned                i;
  int                     index = -1;

  if(len == 0)
    return -1;

  // by name, e.g. "Python" or "c++"
  for(i = 0; (pThis = NedLangGetIndexed(i)) != NULL; ++i)
  {
    if(strlen(pThis->szLang) == len && NedMemICmp(pThis->szLang, szInfo, len) == 0)
    {
      pLang = pThis;
      break;
    }
  }

  // by file extension, e.g. "py", "rs", "bash", or the special case "make"
  if(pLang == NULL)
  {
    if(strcmp(szInfo, "make") == 0)
      strcpy(szName, "Makefile");
    else
    {
      strcpy(szName, "x.");
      strcat(szName, szInfo);
    }
    pLang = NedLangGetNoDef(szName);
  }

  // text in a fence is just comment colored
  if(pLang && !NedLangIsTxt(pLang))
  {
    for(i = 0; (pThis = NedLangGetIndexed(i)) != NULL; ++i)
    {
      if(pThis == pLang)
      {
        index = (int)i;
        break;
      }
    }
  }

  return index;
}

/*-------------------------------------------------------------------------------------------------
  Is the line at the position a Markdown fence? Up to 3 spaces, then 3 backticks.

  If pIndex is NULL, checks for a closing fence (nothing else on the line but whitespace).
  Otherwise checks for an opening fence and returns the language index of the info string (or -1)
  in *pIndex.
-------------------------------------------------------------------------------------------------*/
static bool_t NsyIsFence(const sNsyPos_t *pPos, int *pIndex)
{
  static const sNsyMark_t sFence = { NSY_FENCE, 3, TRUE };
  char                    szInfo[NSY_MAX_INFO + 1];
  unsigned                i;
  unsigned                n = 0;
  int                     c;

  i = 0;
  while(i < 3 && NsyPeek(pPos, i) == ' ')
    ++i;
  if(!NsyMatch(pPos, i, &sFence))
    return FALSE;
  i += sFence.len;

  // allow longer fences
  while(NsyPeek(pPos, i) == '\x60')
    ++i;
  i += NsyWhite(pPos, i);

  if(pIndex == NULL)
  {
    c = NsyPeek(pPos, i);
    return (c < 0 || c == '\n' || c == '\r') ? TRUE : FALSE;
  }

  // get info string (first word)
  while(1)
  {
    c = NsyPeek(pPos, i + n);
    if(c < 0 || c == '\n' || c == '\r' || c == ' ' || c == '\t' || c == '{')
      break;
    if(c == '\x60')
      return FALSE;   // not a fence per CommonMark
    if(n < NSY_MAX_INFO)
      szInfo[n] = (char)c;
    ++n;
  }
  if(n > NSY_MAX_INFO)
    n = 0;            // too long to be a language name
  szInfo[n] = '\0';
  *pIndex = NsyLangFromInfo(szInfo);
  return TRUE;
}

/*-------------------------------------------------------------------------------------------------
  Get the code (NSY_PP_xxx) of the top tracked #if level
-------------------------------------------------------------------------------------------------*/
static unsigned NsyPpTop(const nedSynState_t *pState)
{
  if(pState->ppDepth == 0)
    return NSY_PP_UNTRACKED;
  return (pState->ppStack >> (2 * (pState->ppDepth - 1))) & 3;
}

/*-------------------------------------------------------------------------------------------------
  Set the code of the top tracked #if level
-------------------------------------------------------------------------------------------------*/
static void NsyPpSetTop(nedSynState_t *pState, unsigned code)
{
  unsigned  shift;

  if(pState->ppDepth)
  {
    shift = 2 * (pState->ppDepth - 1);
    pState->ppStack = (pState->ppStack & ~(3UL << shift)) | ((uint32_t)code << shift);
  }
}

/*-------------------------------------------------------------------------------------------------
  Is the state in a dead branch?
-------------------------------------------------------------------------------------------------*/
static bool_t NsyPpIsDead(const nedSynState_t *pState)
{
  return (pState->ppOverflow == 0 && NsyPpTop(pState) >= NSY_PP_DEAD_WAIT) ? TRUE : FALSE;
}

/*-------------------------------------------------------------------------------------------------
  Push an #if level
-------------------------------------------------------------------------------------------------*/
static void NsyPpPush(nedSynState_t *pState, unsigned code)
{
  if(pState->ppOverflow || pState->ppDepth >= NEDSYN_PP_MAX_DEPTH)
  {
    if(pState->ppOverflow < UINT8_MAX)
      ++pState->ppOverflow;
  }
  else
  {
    ++pState->ppDepth;
    NsyPpSetTop(pState, code);
  }
}

/*-------------------------------------------------------------------------------------------------
  Is the line at the position a preprocessor directive we care about? Returns the kind and, for
  #if and #elif, the condition (0, 1, or -1 for anything else).
-------------------------------------------------------------------------------------------------*/
static nsyPpKind_t NsyPpDirective(const sNsyPos_t *pPos, int *pCond)
{
  char          szWord[8];
  unsigned      i;
  unsigned      n = 0;
  int           c;
  int           c2;
  nsyPpKind_t   kind = NSY_PP_NONE;

  *pCond = -1;
  i = NsyWhite(pPos, 0);
  if(NsyPeek(pPos, i) != '#')
    return NSY_PP_NONE;
  ++i;
  i += NsyWhite(pPos, i);
  while(1)
  {
    c = NsyPeek(pPos, i);
    if(c < 'a' || c > 'z')
      break;
    if(n >= sizeof(szWord) - 1)
      return NSY_PP_NONE;
    szWord[n++] = (char)c;
    ++i;
  }
  szWord[n] = '\0';

  if(strcmp(szWord, "if") == 0)
    kind = NSY_PP_IF;
  else if(strcmp(szWord, "ifdef") == 0 || strcmp(szWord, "ifndef") == 0)
    return NSY_PP_IF;
  else if(strcmp(szWord, "elif") == 0)
    kind = NSY_PP_ELIF;
  else if(strcmp(szWord, "else") == 0)
    return NSY_PP_ELSE;
  else if(strcmp(szWord, "endif") == 0)
    return NSY_PP_ENDIF;
  else
    return NSY_PP_NONE;

  // #if or #elif: is the condition a literal 0 or 1?
  i += NsyWhite(pPos, i);
  c = NsyPeek(pPos, i);
  if(c == '0' || c == '1')
  {
    c2 = NsyPeek(pPos, i + 1);
    if(c2 < 0 || c2 == '\n' || c2 == '\r' || c2 == ' ' || c2 == '\t' || c2 == '/')
      *pCond = c - '0';
  }
  return kind;
}

/*-------------------------------------------------------------------------------------------------
  Apply a preprocessor directive to the state. Returns TRUE if the line should be drawn as dead.
-------------------------------------------------------------------------------------------------*/
static bool_t NsyPpApply(nedSynState_t *pState, nsyPpKind_t kind, int cond)
{
  unsigned  top;
  bool_t    fWasDead = NsyPpIsDead(pState);
  bool_t    fDeadLine = fWasDead;

  // inside a dead branch, only count nesting until the matching #else/#elif/#endif
  if(fWasDead && pState->ppDeadNest)
  {
    if(kind == NSY_PP_IF && pState->ppDeadNest < UINT8_MAX)
      ++pState->ppDeadNest;
    else if(kind == NSY_PP_ENDIF)
      --pState->ppDeadNest;
    return TRUE;
  }
  if(fWasDead && kind == NSY_PP_IF)
  {
    pState->ppDeadNest = 1;
    return TRUE;
  }

  top = NsyPpTop(pState);
  switch(kind)
  {
    case NSY_PP_IF:
      if(cond == 0)
        NsyPpPush(pState, NSY_PP_DEAD_WAIT);
      else if(cond == 1)
        NsyPpPush(pState, NSY_PP_LIVE);
      else if(pState->ppDepth || pState->ppOverflow)
        NsyPpPush(pState, NSY_PP_UNTRACKED);
    break;

    case NSY_PP_ELIF:
      if(pState->ppDepth && !pState->ppOverflow)
      {
        if(top == NSY_PP_LIVE)
          NsyPpSetTop(pState, NSY_PP_DEAD_DONE);
        else if(top == NSY_PP_DEAD_WAIT)
          NsyPpSetTop(pState, (cond == 0) ? NSY_PP_DEAD_WAIT : ((cond == 1) ? NSY_PP_LIVE : NSY_PP_UNTRACKED));
      }
    break;

    case NSY_PP_ELSE:
      if(pState->ppDepth && !pState->ppOverflow)
      {
        if(top == NSY_PP_LIVE)
          NsyPpSetTop(pState, NSY_PP_DEAD_DONE);
        else if(top == NSY_PP_DEAD_WAIT)
          NsyPpSetTop(pState, NSY_PP_LIVE);
      }
    break;

    case NSY_PP_ENDIF:
      if(pState->ppOverflow)
        --pState->ppOverflow;
      else if(pState->ppDepth)
      {
        NsyPpSetTop(pState, 0);
        --pState->ppDepth;
      }
    break;

    default:
    break;
  }

  // the directive line that ends a dead branch is drawn normally
  if(fWasDead)
    fDeadLine = FALSE;
  return fDeadLine;
}

/*-------------------------------------------------------------------------------------------------
  Record a comment span on a visible line
-------------------------------------------------------------------------------------------------*/
static void NsySpanAdd(sNedSynLine_t *pLine, long beg, long end)
{
  if(pLine && end > beg && pLine->numSpans < NEDSYN_MAX_SPANS)
  {
    pLine->aSpanBeg[pLine->numSpans] = beg;
    pLine->aSpanEnd[pLine->numSpans] = end;
    ++pLine->numSpans;
  }
}

/*-------------------------------------------------------------------------------------------------
  The fast scanner. Scans one line from the position (which must be at the start of a line).

  On return, the position is at the start of the next line (or end of file), *pState is the state
  at the start of the next line and *pLineLen is the length of the line, not including the '\n'.
  If pLine is not NULL, records the comment spans of the line and the language for the line.

  Returns TRUE if there is a next line, FALSE if the line ended at the end of file.
-------------------------------------------------------------------------------------------------*/
static bool_t NsyScanLine(sNsyCache_t *pCache, sNsyPos_t *pPos, nedSynState_t *pState,
                          sNedSynLine_t *pLine, long *pLineLen)
{
  const sNsyLang_t   *pL        = &pCache->sMain;
  const sNsyMark_t   *pMark;
  const sNsyMark_t   *pBest;
  long                off       = 0;
  long                spanBeg   = -1;
  bool_t              fWhole    = FALSE;
  bool_t              fBolDone  = FALSE;
  bool_t              fNext;
  nsyPpKind_t         kind;
  unsigned            k;
  unsigned            n;
  unsigned            bestPair  = 0;
  int                 index     = -1;
  int                 cond;
  int                 c;

  if(pLine)
  {
    pLine->numSpans = 0;
    pLine->pLang    = pL->pLang;
  }

  // Markdown fences
  if(pL->fFence)
  {
    if(pState->fence)
    {
      if(NsyIsFence(pPos, NULL))
      {
        memset(pState, 0, sizeof(*pState));
        fWhole = TRUE;
      }
      else if(pState->fence == 1)
        fWhole = TRUE;
      else
      {
        pL = NsyInnerLang(pCache, pState->fence - 2);
        if(pLine)
          pLine->pLang = pL->pLang;
      }
    }
    else if(NsyIsFence(pPos, &index))
    {
      memset(pState, 0, sizeof(*pState));
      pState->fence = (uint8_t)((index < 0) ? 1 : index + 2);
      fWhole = TRUE;
    }
  }

  // fast path: the whole line is one color, or the language has no block constructs
  if(fWhole || (pL->numPairs == 0 && !pL->fPreproc && !pL->fFence && pLine == NULL))
    off += NsySkip(pPos, m_aEol);

  else
  {
    // preprocessor: is this line dead? Directives only count when not in a block comment.
    if(pL->fPreproc)
    {
      fWhole = NsyPpIsDead(pState);
      if(pState->block == 0)
      {
        kind = NsyPpDirective(pPos, &cond);
        if(kind != NSY_PP_NONE)
          fWhole = NsyPpApply(pState, kind, cond);
      }
    }

    while(1)
    {
      c = NsyPeek(pPos, 0);
      if(c < 0 || c == '\n')
        break;

      // inside a block comment
      if(pState->block)
      {
        k = pState->block - 1;
        if(spanBeg < 0)
          spanBeg = off;

        // closer only at start of line (e.g. Ruby =end)
        if(pL->aClose[k].fBol)
        {
          n = (off == 0) ? NsyWhite(pPos, 0) : 0;
          if(off == 0 && NsyMatch(pPos, n, &pL->aClose[k]))
          {
            n += pL->aClose[k].len;
            NsyAdvance(pPos, n);
            off += n;
            pState->block = 0;
            pState->nest  = 0;
            NsySpanAdd(pLine, spanBeg, off);
            spanBeg = -1;
          }
          else
            off += NsySkip(pPos, m_aEol);
          fBolDone = TRUE;
          continue;
        }

        off += NsySkip(pPos, pL->aBlock[k]);
        c = NsyPeek(pPos, 0);
        if(c < 0 || c == '\n')
          break;
        if(NsyMatch(pPos, 0, &pL->aClose[k]))
        {
          NsyAdvance(pPos, pL->aClose[k].len);
          off += pL->aClose[k].len;
          if(pState->nest > 1)
            --pState->nest;
          else
          {
            pState->block = 0;
            pState->nest  = 0;
            NsySpanAdd(pLine, spanBeg, off);
            spanBeg = -1;
          }
        }
        else if(pL->fNest && NsyMatch(pPos, 0, &pL->aOpen[k]))
        {
          NsyAdvance(pPos, pL->aOpen[k].len);
          off += pL->aOpen[k].len;
          if(pState->nest < UINT8_MAX)
            ++pState->nest;
        }
        else
        {
          NsyAdvance(pPos, 1);
          ++off;
        }
        continue;
      }

      // openers that only count at the start of the line (e.g. Ruby =begin)
      if(!fBolDone && off == 0 && pL->fBolOpen)
      {
        fBolDone = TRUE;
        n = NsyWhite(pPos, 0);
        for(k = 0; k < pL->numPairs; ++k)
        {
          if(pL->aOpen[k].fBol && NsyMatch(pPos, n, &pL->aOpen[k]))
          {
            spanBeg = off + n;
            n += pL->aOpen[k].len;
            NsyAdvance(pPos, n);
            off += n;
            pState->block = (uint8_t)(k + 1);
            pState->nest  = 1;
            break;
          }
        }
        if(pState->block)
          continue;
      }
      fBolDone = TRUE;

      // skip to something interesting
      off += NsySkip(pPos, pL->aNormal);
      c = NsyPeek(pPos, 0);
      if(c < 0 || c == '\n')
        break;

      // longest block opener or line comment wins. On a tie, the block opener wins.
      pBest = NULL;
      for(k = 0; k < pL->numPairs; ++k)
      {
        pMark = &pL->aOpen[k];
        if(!pMark->fBol && (!pBest || pMark->len > pBest->len) && NsyMatch(pPos, 0, pMark))
        {
          pBest     = pMark;
          bestPair  = k + 1;
        }
      }
      for(k = 0; k < pL->numLineCmts; ++k)
      {
        pMark = &pL->aLineCmt[k];
        if((!pBest || pMark->len > pBest->len) && NsyMatch(pPos, 0, pMark))
        {
          pBest     = pMark;
          bestPair  = 0;
        }
      }

      if(pBest && bestPair)
      {
        spanBeg = off;
        NsyAdvance(pPos, pBest->len);
        off += pBest->len;
        pState->block = (uint8_t)bestPair;
        pState->nest  = 1;
      }
      else if(pBest)
      {
        // line comment: rest of line
        spanBeg = off;
        off += NsySkip(pPos, m_aEol);
        break;
      }
      else
      {
        // a string, or just a lone quote
        n = strchr(pL->szQuotes, c) ? NsyStrLen(pPos, c) : 0;
        if(n == 0)
          n = 1;
        NsyAdvance(pPos, n);
        off += n;
      }
    }
  }

  // end of line
  if(spanBeg >= 0)
    NsySpanAdd(pLine, spanBeg, off);
  if(pLine)
  {
    if(fWhole)
    {
      pLine->numSpans = 0;
      NsySpanAdd(pLine, 0, off);
    }
    pLine->lineLen = off;
  }
  *pLineLen = off;

  fNext = (NsyPeek(pPos, 0) == '\n') ? TRUE : FALSE;
  if(fNext)
    NsyAdvance(pPos, 1);
  return fNext;
}

/*-------------------------------------------------------------------------------------------------
  Validate the cache handle
-------------------------------------------------------------------------------------------------*/
static sNsyCache_t *NsyCache(hNedSyntax_t hSyntax)
{
  sNsyCache_t *pCache = hSyntax;
  if(pCache && pCache->sanchk == NEDSYN_SANCHK)
    return pCache;
  return NULL;
}

/*-------------------------------------------------------------------------------------------------
  Set the language. If changed, resets the cache.
-------------------------------------------------------------------------------------------------*/
static void NsySetLang(sNsyCache_t *pCache, const sNedLanguage_t *pLang)
{
  if(!pCache->fCompiled || NsyLangChanged(&pCache->sMain, pLang))
  {
    NsyInnerFree(pCache);
    NsyLangCompile(&pCache->sMain, pLang);
    pCache->fCompiled = TRUE;
    pCache->numCk     = 1;
  }
}

/*-------------------------------------------------------------------------------------------------
  Called by NedBuffer before any change to any buffer chain
-------------------------------------------------------------------------------------------------*/
static void NsyBufEdit(const sNedBuffer_t *pBuf, unsigned offset)
{
  sNsyCache_t        *pCache;
  const sNedBuffer_t *pHead;
  const sNedBuffer_t *pThis;
  long                pos;

  // quick check: anything to invalidate?
  for(pCache = m_pCacheList; pCache; pCache = pCache->pNext)
  {
    if(pCache->numCk > 1)
      break;
  }
  if(pCache == NULL || pBuf == NULL)
    return;

  pHead = NedBufHead(pBuf);
  for(pCache = m_pCacheList; pCache; pCache = pCache->pNext)
  {
    if(pCache->pBufHead == pHead && pCache->numCk > 1)
    {
      pos = offset;
      for(pThis = pHead; pThis && pThis != pBuf; pThis = pThis->pNext)
        pos += pThis->len;
      NedSyntaxInvalidate(pCache, pos);
    }
  }
}

/*!------------------------------------------------------------------------------------------------
  Create an empty state cache for one buffer chain (one file). The first cache created also
  installs the NedBuffer edit hook.

  @ingroup  ned_syntax
  @param    pBufHead  head of the file's buffer chain
  @return   handle to cache, or NULL if out of memory
*///-----------------------------------------------------------------------------------------------
hNedSyntax_t NedSyntaxNew(sNedBuffer_t *pBufHead)
{
  sNsyCache_t *pCache;

  m_aEol['\n'] = 1;
  NedBufEditHookSet(NsyBufEdit);

  pCache = calloc(1, sizeof(*pCache));
  if(pCache)
  {
    pCache->maxCk = 16;
    pCache->aCk   = calloc(pCache->maxCk, sizeof(sNsyCheckpoint_t));
    if(pCache->aCk == NULL)
    {
      free(pCache);
      return NULL;
    }
    pCache->sanchk      = NEDSYN_SANCHK;
    pCache->pBufHead    = pBufHead;
    pCache->numCk       = 1;
    pCache->aCk[0].line = 1;
    pCache->aCk[0].pos  = 0;
    pCache->pNext       = m_pCacheList;
    m_pCacheList        = pCache;
  }
  return pCache;
}

/*!------------------------------------------------------------------------------------------------
  Free a state cache. Safe to call with NULL.

  @ingroup  ned_syntax
  @param    hSyntax   handle from NedSyntaxNew(), or NULL
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedSyntaxFree(hNedSyntax_t hSyntax)
{
  sNsyCache_t  *pCache = NsyCache(hSyntax);
  sNsyCache_t **ppThis;

  if(pCache)
  {
    for(ppThis = &m_pCacheList; *ppThis; ppThis = &(*ppThis)->pNext)
    {
      if(*ppThis == pCache)
      {
        *ppThis = pCache->pNext;
        break;
      }
    }
    NsyInnerFree(pCache);
    free(pCache->aCk);
    memset(pCache, 0, sizeof(*pCache));
    free(pCache);
  }
}

/*!------------------------------------------------------------------------------------------------
  The file changed at byte position pos. Drops every checkpoint whose line starts after pos. Called
  by the NedBuffer edit hook, so callers rarely need it. Never scans.

  @ingroup  ned_syntax
  @param    hSyntax   handle from NedSyntaxNew(), or NULL (ignored)
  @param    pos       byte offset of the lowest changed byte (0-n)
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedSyntaxInvalidate(hNedSyntax_t hSyntax, long pos)
{
  sNsyCache_t *pCache = NsyCache(hSyntax);

  if(pCache)
  {
    while(pCache->numCk > 1 && pCache->aCk[pCache->numCk - 1].pos > pos)
      --pCache->numCk;
  }
}

/*!------------------------------------------------------------------------------------------------
  Get the state at the start of a line. Starts from the nearest valid checkpoint at or above the
  line, scans forward with the fast scanner and saves new checkpoints on the way. Resets the cache
  if pLang (or its comment settings) changed since the last call.

  @ingroup  ned_syntax
  @param    hSyntax   handle from NedSyntaxNew()
  @param    pLang     language of the file
  @param    line      line 1-n (clipped to the last line)
  @param    pLineBeg  returned: point at the start of that line
  @param    pState    returned: state at the start of that line
  @return   actual line (1-n), smaller than line if the file is shorter
*///-----------------------------------------------------------------------------------------------
long NedSyntaxStateAtLine(hNedSyntax_t hSyntax, const sNedLanguage_t *pLang, long line,
                          sNedPoint_t *pLineBeg, nedSynState_t *pState)
{
  sNsyCache_t        *pCache = NsyCache(hSyntax);
  sNsyCheckpoint_t   *pCk;
  sNsyCheckpoint_t   *aNewCk;
  sNsyPos_t           sPos;
  sNsyPos_t           sNext;
  nedSynState_t       state;
  nedSynState_t       stateNext;
  long                curLine;
  long                pos;
  long                lineLen;
  unsigned            k;

  FlyAssert(pCache && pLang && pLineBeg && pState);
  NsySetLang(pCache, pLang);
  if(line < 1)
    line = 1;

  // start at nearest valid checkpoint
  k = (unsigned)((line - 1) / NEDSYN_CHECKPOINT_LINES);
  if(k >= pCache->numCk)
    k = pCache->numCk - 1;
  pCk       = &pCache->aCk[k];
  curLine   = pCk->line;
  pos       = pCk->pos;
  state     = pCk->state;
  sPos.pBuf = pCache->pBufHead;
  sPos.off  = (unsigned)0;
  NedPointInit(pLineBeg, pCache->pBufHead);
  NedPointFileGotoPos(pLineBeg, pos);
  sPos.pBuf = pLineBeg->pBuf;
  sPos.off  = pLineBeg->offset;
  NsyPosNorm(&sPos);

  // scan forward, saving checkpoints
  while(curLine < line)
  {
    sNext     = sPos;
    stateNext = state;
    if(!NsyScanLine(pCache, &sNext, &stateNext, NULL, &lineLen))
      break;
    sPos  = sNext;
    state = stateNext;
    pos  += lineLen + 1;
    ++curLine;

    if(((curLine - 1) % NEDSYN_CHECKPOINT_LINES) == 0 &&
       (unsigned)((curLine - 1) / NEDSYN_CHECKPOINT_LINES) == pCache->numCk)
    {
      if(pCache->numCk >= pCache->maxCk)
      {
        aNewCk = realloc(pCache->aCk, 2 * pCache->maxCk * sizeof(sNsyCheckpoint_t));
        if(aNewCk)
        {
          pCache->aCk   = aNewCk;
          pCache->maxCk = 2 * pCache->maxCk;
        }
      }
      if(pCache->numCk < pCache->maxCk)
      {
        pCk         = &pCache->aCk[pCache->numCk++];
        pCk->line   = curLine;
        pCk->pos    = pos;
        pCk->state  = state;
      }
    }
  }

  NedPointFileGotoPos(pLineBeg, pos);
  *pState = state;
  return curLine;
}

/*!------------------------------------------------------------------------------------------------
  Fast scan of one whole line. Uses the language from the last NedSyntaxStateAtLine().

  @ingroup  ned_syntax
  @param    hSyntax   handle from NedSyntaxNew()
  @param    pPoint    in: start of line, out: start of next line (or end of file)
  @param    pState    in: state at start of line, out: state at start of next line
  @return   TRUE if there is a next line, FALSE if the line ended at end of file
*///-----------------------------------------------------------------------------------------------
bool_t NedSyntaxLineScan(hNedSyntax_t hSyntax, sNedPoint_t *pPoint, nedSynState_t *pState)
{
  sNsyCache_t  *pCache = NsyCache(hSyntax);
  sNsyPos_t     sPos;
  long          lineLen;
  bool_t        fNext;

  FlyAssert(pCache && pCache->fCompiled);
  sPos.pBuf = pPoint->pBuf;
  sPos.off  = pPoint->offset;
  NsyPosNorm(&sPos);
  fNext = NsyScanLine(pCache, &sPos, pState, NULL, &lineLen);
  pPoint->pBuf    = (sNedBuffer_t *)sPos.pBuf;
  pPoint->offset  = sPos.off;
  return fNext;
}

/*-------------------------------------------------------------------------------------------------
  Checks to see if the word at the point is in the list of string pointers.

  Returns the length of the found string or 0 if not found. pPoint is not moved.
-------------------------------------------------------------------------------------------------*/
static long NsyInWordList(const char **ppList, const sNedPoint_t *pPoint, long maxLen, bool_t fWholeWord)
{
  char          szSymbol[NEDCFG_MAX_WIDTH + 1];
  long          len;
  sNedPoint_t   sPoint;
  nedChar_t     c;

  while(ppList && *ppList)
  {
    len = strlen(*ppList);
    if(len <= maxLen && len < sizeof(szSymbol))
    {
      NedPointStrGet((void *)szSymbol, pPoint, len);
      szSymbol[len] = '\0';
      if(strcmp(szSymbol, *ppList) == 0)
      {
        sPoint = *pPoint;
        NedPointCharAdvance(&sPoint, len);
        c = NedPointCharGet(&sPoint);
        if(!fWholeWord || NedCharType(c) != NedCharType(*szSymbol))
          return len;
      }
    }

    ++ppList;
  }
  return 0L;
}

/*-------------------------------------------------------------------------------------------------
  Checks to see if the word at the point is a number.

  Returns the length of the found number string or 0 if not a number. pPoint is not moved.
-------------------------------------------------------------------------------------------------*/
static long NsyNumberLen(sNedPoint_t sPoint)
{
  long        len = 0;
  nedChar_t   c;
  bool_t      fIsHex = FALSE;

  while(1)
  {
    // 12345, or 0x1e32
    c = NedPointCharGet(&sPoint);
    if(len == 1 && c == 'x')
      fIsHex = TRUE;
    else if(c < '0' || c > '9')
    {
      c = toupper(c);
      if(!fIsHex || (c < 'A' || c > 'F'))
        break;
    }
    ++len;
    NedPointCharNext(&sPoint);
  }

  return len;
}

/*-------------------------------------------------------------------------------------------------
  Get length of string If string doesn't terminate before end of line, considered not a string.

  "this \"is a string",  backtick strings and 'so is this'. Allows double quote, single quote,
  back quote to deliminate a string.

  For text files, the single quote isn't included so words like you'll be willin' aren't a string.

  Returns the length of string, including quotes, or 0 if not a string.
-------------------------------------------------------------------------------------------------*/
static long NsyStringLen(sNedPoint_t sPoint, bool_t fIsText)
{
  const char    szStringChars[] = "'\"`";   // single quote, double quote, back tick
  const char   *psz;
  nedChar_t     c;
  long          len = 0;
  sNedPoint_t   sStart = sPoint;

  // ignore single quotes in text files. Plays havoc with words like it's, or ain't.
  if(fIsText)
    psz = &szStringChars[1];
  else
    psz = szStringChars;

  c   = NedPointCharGet(&sPoint);
  psz = strchr(psz, c);
  if(c && psz)
  {
    len = 1;
    NedPointCharNext(&sPoint);
    while(1)
    {
      c = NedPointCharGet(&sPoint);
      if(c == '\\')
      {
        ++len;
        NedPointCharNext(&sPoint);
      }
      else if(c == *psz)
      {
        // length in bytes, as a UTF-8 character is 1-4 bytes
        NedPointCharNext(&sPoint);
        len = NedPointDifference(&sStart, &sPoint);
        break;
      }

      // if we hit end of line or end of file, not a terminated string
      else if(c == NEDCHAR_EOF || NedCharType(c) == IS_LF)
      {
        len = 0;
        break;
      }

      ++len;
      NedPointCharNext(&sPoint);
    }
  }
  return len;
}

/*-------------------------------------------------------------------------------------------------
  Skip anything that's not a keyword, string or number.

  Returns the length of other text. Never 0.
-------------------------------------------------------------------------------------------------*/
static long NsySkipOther(sNedPoint_t sPoint)
{
  const char    szStringChars[] = "\"'`";   // double quote, single quote, back quote
  nedChar_t     c;
  sNedPoint_t   sThat;
  bool_t        fFirstChar = TRUE;

  sThat = sPoint;

  // special case for ("some quote")
  c = NedPointCharGet(&sThat);
  if(NedCharType(c) == IS_PUNCT)
  {

    while(NedCharType(c) == IS_PUNCT)
    {
      // allows for case of printf("hello"), since both ( and " are IS_PUNCT
      if(!fFirstChar && strchr(szStringChars, c))
        break;
      fFirstChar = FALSE;
      c = NedPointCharGetNext(&sThat);
    }
    // skip following space
    while(NedCharType(c) == IS_SPACE)
    {
      c = NedPointCharGetNext(&sThat);
    }
  }

  // skip word
  else
    NedPointWordNext(&sThat);

  return NedPointDifference(&sPoint, &sThat);
}

/*-------------------------------------------------------------------------------------------------
  Return length of next non-comment symbol (comments are found by the fast scanner). Recognizes
  KEYWORD, CONSTANT (includes strings) and TEXT. The symbol never goes past maxLen, which is the
  end of the line or the start of a comment.

  Returns the length of the symbol (1 - maxLen). Point is not moved.
-------------------------------------------------------------------------------------------------*/
static long NsyNextSymbol(const sNedLanguage_t *pLang, const sNedPoint_t *pPoint, long maxLen, nedSynType_t *pType)
{
  long        len;

  // check for keyword
  len = NsyInWordList(pLang->aszKeywords, pPoint, maxLen, TRUE);
  if(len > 0)
  {
    *pType = NEDSYN_KEYWORD;
    return len;
  }

  // check for numeric and string constants
  *pType = NEDSYN_CONSTANT;
  len = NsyNumberLen(*pPoint);
  if(len <= 0)
    len = NsyStringLen(*pPoint, NedLangIsTxt(pLang));

  // OK, not a keyword, constant or string, skip until another possible one
  if(len <= 0)
  {
    *pType = NEDSYN_TEXT;
    len = NsySkipOther(*pPoint);
  }

  if(len <= 0)
    len = 1;
  if(len > maxLen)
    len = maxLen;
  return len;
}

/*!------------------------------------------------------------------------------------------------
  Start iterating over the symbols of a visible line. Finds the comment spans of the whole line
  (even past the right edge of the screen) and the state at the end of the line.

  @ingroup  ned_syntax
  @param    pLine     iterator to fill in
  @param    hSyntax   handle from NedSyntaxNew(), after NedSyntaxStateAtLine()
  @param    pLineBeg  start of line
  @param    pState    state at start of line
  @return   none
*///-----------------------------------------------------------------------------------------------
void NedSyntaxLineBegin(sNedSynLine_t *pLine, hNedSyntax_t hSyntax, const sNedPoint_t *pLineBeg,
                        const nedSynState_t *pState)
{
  sNsyCache_t  *pCache = NsyCache(hSyntax);
  sNsyPos_t     sPos;
  long          lineLen;

  FlyAssert(pCache && pCache->fCompiled);
  memset(pLine, 0, sizeof(*pLine));
  pLine->sPoint   = *pLineBeg;
  pLine->stateEnd = *pState;
  sPos.pBuf = pLineBeg->pBuf;
  sPos.off  = pLineBeg->offset;
  NsyPosNorm(&sPos);
  NsyScanLine(pCache, &sPos, &pLine->stateEnd, pLine, &lineLen);
}

/*!------------------------------------------------------------------------------------------------
  Get the next symbol on the line. Comment spans come back whole. Other text is split into
  keywords, numbers, strings and plain text, never crossing into a comment span.

  @ingroup  ned_syntax
  @param    pLine     iterator from NedSyntaxLineBegin()
  @param    pLen      returned: length of symbol in file chars (1-n)
  @param    pType     returned: symbol type (color)
  @return   TRUE if a symbol was returned, FALSE at end of line
*///-----------------------------------------------------------------------------------------------
bool_t NedSyntaxLineNext(sNedSynLine_t *pLine, long *pLen, nedSynType_t *pType)
{
  long    gapEnd;
  long    len;

  if(pLine->offset >= pLine->lineLen)
    return FALSE;

  while(pLine->iSpan < pLine->numSpans && pLine->aSpanEnd[pLine->iSpan] <= pLine->offset)
    ++pLine->iSpan;

  if(pLine->iSpan < pLine->numSpans && pLine->aSpanBeg[pLine->iSpan] <= pLine->offset)
  {
    len     = pLine->aSpanEnd[pLine->iSpan] - pLine->offset;
    *pType  = NEDSYN_COMMENT;
  }
  else
  {
    gapEnd  = (pLine->iSpan < pLine->numSpans) ? pLine->aSpanBeg[pLine->iSpan] : pLine->lineLen;
    len     = NsyNextSymbol(pLine->pLang, &pLine->sPoint, gapEnd - pLine->offset, pType);
  }

  NedPointCharAdvance(&pLine->sPoint, len);
  pLine->offset += len;
  *pLen = len;
  return TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Compare two states.

  @ingroup  ned_syntax
  @param    pState1   a state
  @param    pState2   another state
  @return   TRUE if the same
*///-----------------------------------------------------------------------------------------------
bool_t NedSyntaxStateIsSame(const nedSynState_t *pState1, const nedSynState_t *pState2)
{
  return (memcmp(pState1, pState2, sizeof(*pState1)) == 0) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Is this state inside a comment, dead #if code or a Markdown fence with no language?

  @ingroup  ned_syntax
  @param    pState    a state
  @return   TRUE if the next character would be colored as a comment
*///-----------------------------------------------------------------------------------------------
bool_t NedSyntaxStateIsComment(const nedSynState_t *pState)
{
  return (pState->block || pState->fence == 1 || NsyPpIsDead(pState)) ? TRUE : FALSE;
}
