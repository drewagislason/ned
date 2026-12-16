/*!************************************************************************************************
  @file nedmap.c

  @brief  Generates the key binding and command tables for docs/NedManual.md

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

  nedmap reads the ned source code and prints Markdown tables, so the tables always match the code.
  After changing a keymap or command, run nedmap and paste the output into docs/NedManual.md.

    nedmap -k    keymap table, docs/NedManual.md "2.7 Default Key Binding Quick Reference"
                 from maNedKeyMapDefault[] in src/NedKeyMap.c, in table order, skipping keys
                 mapped to DoNothing. Key names come from flylibc FlyKeyName().
    nedmap -c    command list table, docs/NedManual.md "5.1 - Ned Command List"
                 from maNedCmdList[] in src/NedCmd.c, in table order.

  The ned source folder is found relative to the current folder (run from ned/ or ned/tools/),
  or given with -s <ned_src_dir>. FlyKey.h is found in <ned_src_dir>/../../flylibc/inc, or given
  with -f <flylibc_dir>.

*///***********************************************************************************************
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "FlyKey.h"

#define NM_MAX_ITEMS      512
#define NM_MAX_NAME       64
#define NM_MAX_DEFINES    512
#define NM_KEY_COLS       2       // key/command pairs per row in the 2.7 table
#define NM_CMD_COLS       4       // commands per row in the 5.1 table (fits in 99 characters)
#define NM_MAX_LINE       99      // longest table line allowed in NedManual.md

typedef struct
{
  char  szKey[NM_MAX_NAME];
  char  szCmd[NM_MAX_NAME];
} nmKeyCmd_t;

typedef struct
{
  char  szName[NM_MAX_NAME];
  int   value;
} nmDefine_t;

static nmKeyCmd_t   m_aKeyCmds[NM_MAX_ITEMS];
static unsigned     m_nKeyCmds;
static char         m_aszCmds[NM_MAX_ITEMS][NM_MAX_NAME];
static unsigned     m_nCmds;
static nmDefine_t   m_aDefines[NM_MAX_DEFINES];
static unsigned     m_nDefines;

/*-------------------------------------------------------------------------------------------------
  Read a whole file into a malloc'd, NUL terminated string. Returns NULL if it can't be read.
-------------------------------------------------------------------------------------------------*/
static char * NmReadFile(const char *szPath)
{
  FILE     *fp;
  long      len;
  char     *psz;
  size_t    nRead;

  fp = fopen(szPath, "rb");
  if(fp == NULL)
    return NULL;
  if(fseek(fp, 0, SEEK_END) != 0 || (len = ftell(fp)) < 0 || fseek(fp, 0, SEEK_SET) != 0)
  {
    fclose(fp);
    return NULL;
  }
  psz = malloc((size_t)len + 1);
  if(psz == NULL)
  {
    fclose(fp);
    return NULL;
  }
  nRead = fread(psz, 1, (size_t)len, fp);
  fclose(fp);
  psz[nRead] = '\0';
  return psz;
}

/*-------------------------------------------------------------------------------------------------
  Replace comments with spaces (newlines kept), so table entries are easy to scan. String and
  character literals are left alone.
-------------------------------------------------------------------------------------------------*/
static void NmStripComments(char *psz)
{
  char   *p = psz;

  while(*p)
  {
    if(p[0] == '/' && p[1] == '/')
    {
      while(*p && *p != '\n')
        *p++ = ' ';
    }
    else if(p[0] == '/' && p[1] == '*')
    {
      *p++ = ' ';
      *p++ = ' ';
      while(*p && !(p[0] == '*' && p[1] == '/'))
      {
        if(*p != '\n')
          *p = ' ';
        ++p;
      }
      if(*p)
      {
        *p++ = ' ';
        *p++ = ' ';
      }
    }
    else if(*p == '"' || *p == '\'')
    {
      char quote = *p++;
      while(*p && *p != quote)
      {
        if(*p == '\\' && p[1])
          ++p;
        ++p;
      }
      if(*p)
        ++p;
    }
    else
      ++p;
  }
}

static int NmIsIdentChar(int c)
{
  return isalnum((unsigned char)c) || c == '_';
}

/*-------------------------------------------------------------------------------------------------
  Find "name[] = {" in the source and return a pointer to the '{', or NULL.
-------------------------------------------------------------------------------------------------*/
static char * NmFindArray(char *psz, const char *szName)
{
  char   *p = psz;
  size_t  len = strlen(szName);

  while((p = strstr(p, szName)) != NULL)
  {
    char *q = p + len;
    int   fBoundary = (p == psz) || !NmIsIdentChar((unsigned char)p[-1]);

    while(isspace((unsigned char)*q))
      ++q;
    if(fBoundary && q[0] == '[' && q[1] == ']')
    {
      q += 2;
      while(isspace((unsigned char)*q))
        ++q;
      if(*q == '=')
      {
        ++q;
        while(isspace((unsigned char)*q))
          ++q;
        if(*q == '{')
          return q;
      }
    }
    p += len;
  }
  return NULL;
}

/*-------------------------------------------------------------------------------------------------
  Read an identifier at *pp (after skipping spaces). Returns length, 0 if none.
-------------------------------------------------------------------------------------------------*/
static size_t NmReadIdent(char **pp, char *szOut, size_t outSize)
{
  char   *p = *pp;
  size_t  n = 0;

  while(isspace((unsigned char)*p))
    ++p;
  while(NmIsIdentChar((unsigned char)p[n]))
    ++n;
  if(n == 0 || n >= outSize)
    return 0;
  memcpy(szOut, p, n);
  szOut[n] = '\0';
  *pp = p + n;
  return n;
}

static char * NmSkipSpace(char *p)
{
  while(isspace((unsigned char)*p))
    ++p;
  return p;
}

/*-------------------------------------------------------------------------------------------------
  Collect "#define FLY_KEY_xxx <number>" lines from FlyKey.h
-------------------------------------------------------------------------------------------------*/
static int NmReadDefines(const char *szPath)
{
  char   *psz = NmReadFile(szPath);
  char   *line;

  if(psz == NULL)
    return 0;
  NmStripComments(psz);

  for(line = psz; line && *line; )
  {
    char *next = strchr(line, '\n');
    char *p = NmSkipSpace(line);

    if(next)
      *next = '\0';
    if(*p == '#')
    {
      char szWord[NM_MAX_NAME];
      p = NmSkipSpace(p + 1);
      if(NmReadIdent(&p, szWord, sizeof(szWord)) && strcmp(szWord, "define") == 0)
      {
        if(NmReadIdent(&p, szWord, sizeof(szWord)) && strncmp(szWord, "FLY_KEY_", 8) == 0)
        {
          p = NmSkipSpace(p);
          if(isdigit((unsigned char)*p) && m_nDefines < NM_MAX_DEFINES)
          {
            strcpy(m_aDefines[m_nDefines].szName, szWord);
            m_aDefines[m_nDefines].value = (int)strtol(p, NULL, 0);
            ++m_nDefines;
          }
        }
      }
    }
    line = next ? next + 1 : NULL;
  }
  free(psz);
  return m_nDefines > 0;
}

static int NmDefineValue(const char *szName, int *pValue)
{
  unsigned  i;

  for(i = 0; i < m_nDefines; ++i)
  {
    if(strcmp(m_aDefines[i].szName, szName) == 0)
    {
      *pValue = m_aDefines[i].value;
      return 1;
    }
  }
  return 0;
}

/*-------------------------------------------------------------------------------------------------
  Read maNedKeyMapDefault[] from src/NedKeyMap.c: { FLY_KEY_xxx, NedCmdYyy }, in table order,
  skipping keys mapped to NedCmdDoNothing.
-------------------------------------------------------------------------------------------------*/
static int NmReadKeyMap(const char *szPath)
{
  char   *psz = NmReadFile(szPath);
  char   *p;
  int     fOk = 1;

  if(psz == NULL)
  {
    fprintf(stderr, "nedmap: can't read %s\n", szPath);
    return 0;
  }
  NmStripComments(psz);
  p = NmFindArray(psz, "maNedKeyMapDefault");
  if(p == NULL)
  {
    fprintf(stderr, "nedmap: maNedKeyMapDefault[] not found in %s\n", szPath);
    free(psz);
    return 0;
  }

  ++p;  // past '{'
  for(;;)
  {
    char  szKey[NM_MAX_NAME];
    char  szCmd[NM_MAX_NAME];
    int   value;
    const char *szKeyName;

    p = NmSkipSpace(p);
    if(*p == '}')
      break;
    if(*p != '{')
    {
      fprintf(stderr, "nedmap: unexpected text in maNedKeyMapDefault[]: %.20s\n", p);
      fOk = 0;
      break;
    }
    ++p;
    if(!NmReadIdent(&p, szKey, sizeof(szKey)))
    {
      fprintf(stderr, "nedmap: expected key name in maNedKeyMapDefault[]\n");
      fOk = 0;
      break;
    }
    p = NmSkipSpace(p);
    if(*p != ',')
    {
      fprintf(stderr, "nedmap: expected ',' after %s in maNedKeyMapDefault[]\n", szKey);
      fOk = 0;
      break;
    }
    ++p;
    if(!NmReadIdent(&p, szCmd, sizeof(szCmd)))
    {
      fprintf(stderr, "nedmap: expected command after %s in maNedKeyMapDefault[]\n", szKey);
      fOk = 0;
      break;
    }
    p = NmSkipSpace(p);
    if(*p == ',')   // optional trailing comma
      p = NmSkipSpace(p + 1);
    if(*p != '}')
    {
      fprintf(stderr, "nedmap: expected '}' after %s in maNedKeyMapDefault[]\n", szCmd);
      fOk = 0;
      break;
    }
    ++p;
    p = NmSkipSpace(p);
    if(*p == ',')
      ++p;

    if(strcmp(szCmd, "NedCmdDoNothing") == 0)
      continue;

    if(!NmDefineValue(szKey, &value))
    {
      fprintf(stderr, "nedmap: %s is not defined in FlyKey.h\n", szKey);
      fOk = 0;
      break;
    }
    szKeyName = FlyKeyName((flyKey_t)value);
    if(szKeyName == NULL || *szKeyName == '\0')
    {
      fprintf(stderr, "nedmap: FlyKeyName() has no name for %s\n", szKey);
      fOk = 0;
      break;
    }
    if(strncmp(szCmd, "NedCmd", 6) != 0 || szCmd[6] == '\0')
    {
      fprintf(stderr, "nedmap: unexpected command %s in maNedKeyMapDefault[]\n", szCmd);
      fOk = 0;
      break;
    }
    if(m_nKeyCmds >= NM_MAX_ITEMS)
    {
      fprintf(stderr, "nedmap: too many keys\n");
      fOk = 0;
      break;
    }
    if(strlen(szKeyName) >= NM_MAX_NAME)
    {
      fprintf(stderr, "nedmap: key name too long for %s\n", szKey);
      fOk = 0;
      break;
    }
    strcpy(m_aKeyCmds[m_nKeyCmds].szKey, szKeyName);
    strcpy(m_aKeyCmds[m_nKeyCmds].szCmd, szCmd + 6);
    ++m_nKeyCmds;
  }

  free(psz);
  return fOk;
}

/*-------------------------------------------------------------------------------------------------
  Read maNedCmdList[] from src/NedCmd.c: { "Name", NedCmdName ... }, in table order.
-------------------------------------------------------------------------------------------------*/
static int NmReadCmdList(const char *szPath)
{
  char   *psz = NmReadFile(szPath);
  char   *p;
  int     fOk = 1;

  if(psz == NULL)
  {
    fprintf(stderr, "nedmap: can't read %s\n", szPath);
    return 0;
  }
  NmStripComments(psz);
  p = NmFindArray(psz, "maNedCmdList");
  if(p == NULL)
  {
    fprintf(stderr, "nedmap: maNedCmdList[] not found in %s\n", szPath);
    free(psz);
    return 0;
  }

  ++p;
  for(;;)
  {
    char   *end;
    size_t  n;

    p = NmSkipSpace(p);
    if(*p == '}')
      break;
    if(*p != '{')
    {
      fprintf(stderr, "nedmap: unexpected text in maNedCmdList[]: %.20s\n", p);
      fOk = 0;
      break;
    }
    p = NmSkipSpace(p + 1);
    if(*p != '"')
    {
      fprintf(stderr, "nedmap: expected quoted command name in maNedCmdList[]\n");
      fOk = 0;
      break;
    }
    end = strchr(p + 1, '"');
    n = end ? (size_t)(end - (p + 1)) : 0;
    if(end == NULL || n == 0 || n >= NM_MAX_NAME || m_nCmds >= NM_MAX_ITEMS)
    {
      fprintf(stderr, "nedmap: bad command name in maNedCmdList[]\n");
      fOk = 0;
      break;
    }
    memcpy(m_aszCmds[m_nCmds], p + 1, n);
    m_aszCmds[m_nCmds][n] = '\0';
    ++m_nCmds;

    // skip to the closing '}' of this entry
    p = strchr(end, '}');
    if(p == NULL)
    {
      fprintf(stderr, "nedmap: missing '}' in maNedCmdList[]\n");
      fOk = 0;
      break;
    }
    ++p;
    p = NmSkipSpace(p);
    if(*p == ',')
      ++p;
  }

  free(psz);
  return fOk;
}

/*-------------------------------------------------------------------------------------------------
  Print one Markdown table cell: text padded to width, then " | " or end of line.
-------------------------------------------------------------------------------------------------*/
static void NmPrintCell(const char *szText, unsigned width, int fLast)
{
  if(fLast)
    printf("%s", szText);
  else
    printf("%-*s | ", (int)width, szText);
}

static void NmPrintDashCell(unsigned width, int fLast)
{
  unsigned  i;

  putchar(':');
  for(i = 1; i < width; ++i)
    putchar('-');
  if(fLast)
    putchar('\n');
  else
    printf(" | ");
}

/*-------------------------------------------------------------------------------------------------
  Check a printed line length. Lines are rebuilt here to measure them.
-------------------------------------------------------------------------------------------------*/
static int NmCheckLen(const char *szWhat, size_t len)
{
  if(len > NM_MAX_LINE)
  {
    fprintf(stderr, "nedmap: warning: %s line is %u characters, more than %u\n",
            szWhat, (unsigned)len, (unsigned)NM_MAX_LINE);
    return 0;
  }
  return 1;
}

/*-------------------------------------------------------------------------------------------------
  -k: the 2.7 Default Key Binding Quick Reference table
-------------------------------------------------------------------------------------------------*/
static int NmPrintKeyMap(void)
{
  unsigned  cols = NM_KEY_COLS * 2;
  unsigned  width[NM_KEY_COLS * 2];
  unsigned  rows = (m_nKeyCmds + NM_KEY_COLS - 1) / NM_KEY_COLS;
  unsigned  r;
  unsigned  c;
  unsigned  i;
  int       fOk = 1;

  for(c = 0; c < cols; ++c)
    width[c] = strlen((c & 1) ? "Command" : "Key");

  for(i = 0; i < m_nKeyCmds; ++i)
  {
    unsigned  k = (i % NM_KEY_COLS) * 2;
    size_t    len = strlen(m_aKeyCmds[i].szKey);
    if(len > width[k])
      width[k] = (unsigned)len;
    len = strlen(m_aKeyCmds[i].szCmd);
    if(len > width[k + 1])
      width[k + 1] = (unsigned)len;
  }

  // header
  for(c = 0; c < cols; ++c)
    NmPrintCell((c & 1) ? "Command" : "Key", width[c], c == cols - 1);
  putchar('\n');
  for(c = 0; c < cols; ++c)
    NmPrintDashCell(width[c], c == cols - 1);

  // data, row by row
  for(r = 0; r < rows; ++r)
  {
    size_t  len = 0;
    for(c = 0; c < NM_KEY_COLS; ++c)
    {
      i = r * NM_KEY_COLS + c;
      NmPrintCell(i < m_nKeyCmds ? m_aKeyCmds[i].szKey : "", width[c * 2], 0);
      NmPrintCell(i < m_nKeyCmds ? m_aKeyCmds[i].szCmd : "", width[c * 2 + 1], c == NM_KEY_COLS - 1);
    }
    // an empty last cell ends with " |", as in the manual
    if(r * NM_KEY_COLS + NM_KEY_COLS - 1 >= m_nKeyCmds)
      putchar('|');
    putchar('\n');
    for(c = 0; c < cols - 1; ++c)
      len += width[c] + 3;
    i = r * NM_KEY_COLS + NM_KEY_COLS - 1;
    len += (i < m_nKeyCmds) ? strlen(m_aKeyCmds[i].szCmd) : 2;   // " |" if empty
    fOk &= NmCheckLen("keymap", len);
  }

  printf("\n%u Mapped Keys\n", m_nKeyCmds);
  return fOk;
}

/*-------------------------------------------------------------------------------------------------
  -c: the 5.1 Ned Command List table
-------------------------------------------------------------------------------------------------*/
static int NmPrintCmdList(void)
{
  unsigned  cols = NM_CMD_COLS;
  unsigned  width[NM_CMD_COLS];
  unsigned  rows = (m_nCmds + cols - 1) / cols;
  unsigned  r;
  unsigned  c;
  unsigned  i;
  int       fOk = 1;
  size_t    lineLen;

  for(c = 0; c < cols; ++c)
  {
    width[c] = strlen("Command");
    for(r = 0; r < rows; ++r)
    {
      i = r * cols + c;
      if(i < m_nCmds && strlen(m_aszCmds[i]) > width[c])
        width[c] = (unsigned)strlen(m_aszCmds[i]);
    }
  }

  for(c = 0; c < cols; ++c)
    NmPrintCell("Command", width[c], c == cols - 1);
  putchar('\n');
  for(c = 0; c < cols; ++c)
    NmPrintDashCell(width[c], c == cols - 1);

  for(r = 0; r < rows; ++r)
  {
    // is the last cell of this row empty? then it gets the "." end marker
    unsigned  lastIdx = r * cols + cols - 1;
    for(c = 0; c < cols; ++c)
    {
      const char *szText = "";
      i = r * cols + c;
      if(i < m_nCmds)
        szText = m_aszCmds[i];
      else if(r == rows - 1 && c == cols - 1 && lastIdx >= m_nCmds)
        szText = ".";
      NmPrintCell(szText, width[c], c == cols - 1);
    }
    putchar('\n');
  }

  lineLen = 3 * (cols - 1);
  for(c = 0; c < cols; ++c)
    lineLen += width[c];
  fOk &= NmCheckLen("command list", lineLen);

  printf("\nTotal commands: %u\n", m_nCmds);
  return fOk;
}

/*-------------------------------------------------------------------------------------------------
  Return TRUE if szDir/szFile can be opened.
-------------------------------------------------------------------------------------------------*/
static int NmExists(const char *szDir, const char *szFile, char *szOut, size_t outSize)
{
  FILE *fp;

  if(strlen(szDir) + strlen(szFile) + 2 > outSize)
    return 0;
  sprintf(szOut, "%s/%s", szDir, szFile);
  fp = fopen(szOut, "rb");
  if(fp == NULL)
    return 0;
  fclose(fp);
  return 1;
}

static void NmUsage(void)
{
  printf("nedmap - generate Markdown tables for docs/NedManual.md from the ned source\n");
  printf("usage: nedmap -k | -c [-s <ned_src_dir>] [-f <flylibc_dir>]\n");
  printf("  -k   keymap table for \"2.7 Default Key Binding Quick Reference\"\n");
  printf("  -c   command list table for \"5.1 - Ned Command List\"\n");
  printf("  -s   ned src folder (default: src or ../src)\n");
  printf("  -f   flylibc folder (default: <ned_src_dir>/../../flylibc)\n");
}

int main(int argc, char *argv[])
{
  const char   *szSrc = NULL;
  const char   *szFly = NULL;
  int           mode = 0;
  int           i;
  char          szPath[1024];
  char          szSrcDir[512];
  char          szFlyHdr[1024];
  int           fOk;

  for(i = 1; i < argc; ++i)
  {
    if(strcmp(argv[i], "-k") == 0 && mode == 0)
      mode = 'k';
    else if(strcmp(argv[i], "-c") == 0 && mode == 0)
      mode = 'c';
    else if(strcmp(argv[i], "-s") == 0 && i + 1 < argc)
      szSrc = argv[++i];
    else if(strcmp(argv[i], "-f") == 0 && i + 1 < argc)
      szFly = argv[++i];
    else
    {
      fprintf(stderr, "nedmap: bad argument %s\n", argv[i]);
      NmUsage();
      return 1;
    }
  }
  if(mode == 0)
  {
    NmUsage();
    return 1;
  }

  // find the ned src folder
  if(szSrc)
    strcpy(szSrcDir, szSrc);
  else if(NmExists("src", "NedKeyMap.c", szPath, sizeof(szPath)))
    strcpy(szSrcDir, "src");
  else if(NmExists("../src", "NedKeyMap.c", szPath, sizeof(szPath)))
    strcpy(szSrcDir, "../src");
  else
  {
    fprintf(stderr, "nedmap: can't find src/NedKeyMap.c, run from ned/ or ned/tools/, or use -s\n");
    return 1;
  }

  if(mode == 'k')
  {
    // find FlyKey.h
    if(szFly)
    {
      if(!NmExists(szFly, "inc/FlyKey.h", szFlyHdr, sizeof(szFlyHdr)))
      {
        fprintf(stderr, "nedmap: can't find %s/inc/FlyKey.h\n", szFly);
        return 1;
      }
    }
    else
    {
      char szFlyDir[600];
      sprintf(szFlyDir, "%s/../../flylibc", szSrcDir);
      if(!NmExists(szFlyDir, "inc/FlyKey.h", szFlyHdr, sizeof(szFlyHdr)))
      {
        fprintf(stderr, "nedmap: can't find flylibc/inc/FlyKey.h, use -f <flylibc_dir>\n");
        return 1;
      }
    }
    if(!NmReadDefines(szFlyHdr))
    {
      fprintf(stderr, "nedmap: no FLY_KEY_ defines found in %s\n", szFlyHdr);
      return 1;
    }
    sprintf(szPath, "%s/NedKeyMap.c", szSrcDir);
    fOk = NmReadKeyMap(szPath);
    if(fOk)
      fOk = NmPrintKeyMap();
  }
  else
  {
    sprintf(szPath, "%s/NedCmd.c", szSrcDir);
    fOk = NmReadCmdList(szPath);
    if(fOk)
      fOk = NmPrintCmdList();
  }

  return fOk ? 0 : 1;
}
