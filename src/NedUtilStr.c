/*!************************************************************************************************
  @file NedStrUtil.c

  @brief  Ned String Utilities implementation - various things to manipulate strings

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

  @ingroup  ned_utils

*///***********************************************************************************************
#include "NedUtilStr.h"
#include "NedLog.h"

char szNedUtilPath[PATH_MAX];

/*!------------------------------------------------------------------------------------------------
  Returns a string buffer of size PATH_MAX
  @return   ptr to temporary string of size PATH_MAX
*///-----------------------------------------------------------------------------------------------
char * NedStrTmpBuf(void)
{
  return szNedUtilPath;
}

/*!------------------------------------------------------------------------------------------------
  Returns size of the temporary buffer
  @return size of temporary buffer
*///-----------------------------------------------------------------------------------------------
unsigned NedStrTmpBufMaxLen(void)
{
  return (unsigned)(sizeof(szNedUtilPath) - 1);
}

/*!------------------------------------------------------------------------------------------------
  Skips preceding and trailing whitespace on szSrc. Fills szDst with up to len characters. always
  NULL terminates szDst (assume len i.

  @param    szDst     destination for argument
  @param    szSrc     source string
  @param    size      max length of destination string (sizeof() -1), must be at least 1
  @return  pointer to szSrc after processing.
*///-----------------------------------------------------------------------------------------------
const char * NedStrArgCpy(char *szDst, const char *szSrc, size_t size)
{
  if(size)
  {
    --size;

    // skip preceding whitespace
    while(*szSrc && isspace(*szSrc))
      ++szSrc;

    // copy as much of arg as we can (up to size-1)
    while(*szSrc && !isspace(*szSrc))
    {
      if(size)
      {
        *szDst++ = *szSrc;
        --size;
      }
      ++szSrc;
    }

    // skip post whitespace
    while(*szSrc && isspace(*szSrc))
      ++szSrc;
  }
  *szDst = '\0';

  return szSrc;
}

/*!------------------------------------------------------------------------------------------------
  Return the character type, useful in finding end of word, and other things.

  @param    c      character (0x00-0xff)

  @return   One of IS_ALNUM, IS_SPACE, IS_LF, IS_EOF, IS_PUNCT
*///-----------------------------------------------------------------------------------------------
nedCharType_t NedCharType(nedChar_t c)
{
  nedCharType_t type;
  if( isalnum((int)c) || (c == '_') || ((c >= 0x80) && (c != NEDCHAR_EOF)) )
    type = IS_ALNUM;
  else if( (c == ' ')  || (c == '\t') )
    type = IS_SPACE;
  else if( (c == '\n') || (c == '\r') )
    type = IS_LF;
  else if(c == NEDCHAR_EOF)
    type = IS_EOF;
  else
    type = IS_PUNCT;
  return type;
}

/*!------------------------------------------------------------------------------------------------
  Get the length of the UTF-8 character at pData. Overlong forms, surrogates (U+D800-U+DFFF) and
  code points above U+10FFFF are not valid UTF-8.

  @ingroup  ned_utils
  @param    pData     pointer to 1 or more bytes
  @param    len       number of bytes available at pData

  @return   1 for an ASCII byte, 2-4 for a valid UTF-8 sequence, or 0 if invalid or incomplete
*///-----------------------------------------------------------------------------------------------
unsigned NedUtf8CharLen(const uint8_t *pData, long len)
{
  unsigned  n;
  unsigned  i;
  uint8_t   b;

  if(len < 1)
    return 0;
  b = pData[0];
  if(b < 0x80)
    return 1;
  if(b >= 0xc2 && b <= 0xdf)
    n = 2;
  else if(b >= 0xe0 && b <= 0xef)
    n = 3;
  else if(b >= 0xf0 && b <= 0xf4)
    n = 4;
  else
    return 0;   // stray continuation byte, overlong lead c0/c1, or f5-ff
  if(len < (long)n)
    return 0;
  for(i = 1; i < n; ++i)
  {
    if((pData[i] & 0xc0) != 0x80)
      return 0;
  }
  if((b == 0xe0 && pData[1] < 0xa0) || (b == 0xed && pData[1] > 0x9f) ||
     (b == 0xf0 && pData[1] < 0x90) || (b == 0xf4 && pData[1] > 0x8f))
    return 0;
  return n;
}

/*!------------------------------------------------------------------------------------------------
  Get the Unicode code point of the character at pData. Use NedUtf8CharLen() first, as this does
  not check for invalid UTF-8.

  @ingroup  ned_utils
  @param    pData     pointer to an ASCII byte or a valid UTF-8 character

  @return   Unicode code point
*///-----------------------------------------------------------------------------------------------
nedKey_t NedUtf8CharGet(const uint8_t *pData)
{
  nedKey_t  c = pData[0];

  if(c >= 0xf0)
    c = ((c & 0x07) << 18) | ((nedKey_t)(pData[1] & 0x3f) << 12) | ((pData[2] & 0x3f) << 6) | (pData[3] & 0x3f);
  else if(c >= 0xe0)
    c = ((c & 0x0f) << 12) | ((pData[1] & 0x3f) << 6) | (pData[2] & 0x3f);
  else if(c >= 0xc0)
    c = ((c & 0x1f) << 6) | (pData[1] & 0x3f);
  return c;
}

/*!------------------------------------------------------------------------------------------------
  Convert a Unicode code point to 1-4 UTF-8 bytes. pDst must have room for 4 bytes. Not '\0'
  terminated.

  @ingroup  ned_utils
  @param    pDst      destination for the UTF-8 bytes
  @param    c         Unicode code point

  @return   length 1-4, or 0 if not a valid code point (surrogate or above U+10FFFF)
*///-----------------------------------------------------------------------------------------------
unsigned NedUtf8CharPut(uint8_t *pDst, nedKey_t c)
{
  unsigned  len = 0;

  if(c < 0x80)
  {
    pDst[0] = (uint8_t)c;
    len = 1;
  }
  else if(c < 0x800)
  {
    pDst[0] = (uint8_t)(0xc0 | (c >> 6));
    pDst[1] = (uint8_t)(0x80 | (c & 0x3f));
    len = 2;
  }
  else if(c < 0x10000)
  {
    if(c < 0xd800 || c > 0xdfff)
    {
      pDst[0] = (uint8_t)(0xe0 | (c >> 12));
      pDst[1] = (uint8_t)(0x80 | ((c >> 6) & 0x3f));
      pDst[2] = (uint8_t)(0x80 | (c & 0x3f));
      len = 3;
    }
  }
  else if(c <= 0x10ffff)
  {
    pDst[0] = (uint8_t)(0xf0 | (c >> 18));
    pDst[1] = (uint8_t)(0x80 | ((c >> 12) & 0x3f));
    pDst[2] = (uint8_t)(0x80 | ((c >> 6) & 0x3f));
    pDst[3] = (uint8_t)(0x80 | (c & 0x3f));
    len = 4;
  }
  return len;
}

/*-------------------------------------------------------------------------------------------------
  Range of Unicode code points, first-last inclusive. Tables are sorted for binary search.
-------------------------------------------------------------------------------------------------*/
typedef struct
{
  uint32_t  first;
  uint32_t  last;
} nedUtf8Range_t;

// zero-width characters: combining marks, variation selectors, zero-width space/joiner, etc.
// (generated from Unicode 15.1, same as wcwidth() == 0)
static const nedUtf8Range_t m_aZeroWidth[] =
{
  { 0x00300, 0x0036f }, { 0x00483, 0x00489 }, { 0x00591, 0x005bd }, { 0x005bf, 0x005bf }, { 0x005c1, 0x005c2 },
  { 0x005c4, 0x005c5 }, { 0x005c7, 0x005c9 }, { 0x00610, 0x0061a }, { 0x0061c, 0x0061c }, { 0x0064b, 0x0065f },
  { 0x00670, 0x00670 }, { 0x006d6, 0x006dc }, { 0x006df, 0x006e4 }, { 0x006e7, 0x006e8 }, { 0x006ea, 0x006ed },
  { 0x00711, 0x00711 }, { 0x00730, 0x0074a }, { 0x007a6, 0x007b0 }, { 0x007eb, 0x007f3 }, { 0x007fd, 0x007fd },
  { 0x00816, 0x00819 }, { 0x0081b, 0x00823 }, { 0x00825, 0x00827 }, { 0x00829, 0x0082d }, { 0x00859, 0x0085b },
  { 0x00897, 0x0089f }, { 0x008ca, 0x008e1 }, { 0x008e3, 0x00903 }, { 0x0093a, 0x0093c }, { 0x0093e, 0x0094f },
  { 0x00951, 0x00957 }, { 0x00962, 0x00963 }, { 0x00981, 0x00983 }, { 0x009bc, 0x009bc }, { 0x009be, 0x009c4 },
  { 0x009c7, 0x009c8 }, { 0x009cb, 0x009cd }, { 0x009d7, 0x009d7 }, { 0x009e2, 0x009e3 }, { 0x009fe, 0x009fe },
  { 0x00a01, 0x00a03 }, { 0x00a3c, 0x00a3c }, { 0x00a3e, 0x00a42 }, { 0x00a47, 0x00a48 }, { 0x00a4b, 0x00a4d },
  { 0x00a51, 0x00a51 }, { 0x00a70, 0x00a71 }, { 0x00a75, 0x00a75 }, { 0x00a81, 0x00a83 }, { 0x00abc, 0x00abc },
  { 0x00abe, 0x00ac5 }, { 0x00ac7, 0x00ac9 }, { 0x00acb, 0x00acd }, { 0x00ae2, 0x00ae3 }, { 0x00afa, 0x00aff },
  { 0x00b01, 0x00b03 }, { 0x00b3c, 0x00b3c }, { 0x00b3e, 0x00b44 }, { 0x00b47, 0x00b48 }, { 0x00b4b, 0x00b4d },
  { 0x00b53, 0x00b57 }, { 0x00b62, 0x00b63 }, { 0x00b82, 0x00b82 }, { 0x00bbe, 0x00bc2 }, { 0x00bc6, 0x00bc8 },
  { 0x00bca, 0x00bcd }, { 0x00bd7, 0x00bd7 }, { 0x00c00, 0x00c04 }, { 0x00c3c, 0x00c3c }, { 0x00c3e, 0x00c44 },
  { 0x00c46, 0x00c48 }, { 0x00c4a, 0x00c4d }, { 0x00c55, 0x00c56 }, { 0x00c62, 0x00c63 }, { 0x00c81, 0x00c83 },
  { 0x00cbc, 0x00cbc }, { 0x00cbe, 0x00cc4 }, { 0x00cc6, 0x00cc8 }, { 0x00cca, 0x00ccd }, { 0x00cd5, 0x00cd6 },
  { 0x00ce2, 0x00ce3 }, { 0x00cf3, 0x00cf3 }, { 0x00d00, 0x00d03 }, { 0x00d3b, 0x00d3c }, { 0x00d3e, 0x00d44 },
  { 0x00d46, 0x00d48 }, { 0x00d4a, 0x00d4d }, { 0x00d57, 0x00d57 }, { 0x00d62, 0x00d63 }, { 0x00d81, 0x00d83 },
  { 0x00dca, 0x00dca }, { 0x00dcf, 0x00dd4 }, { 0x00dd6, 0x00dd6 }, { 0x00dd8, 0x00ddf }, { 0x00df2, 0x00df3 },
  { 0x00e31, 0x00e31 }, { 0x00e34, 0x00e3a }, { 0x00e47, 0x00e4e }, { 0x00eb1, 0x00eb1 }, { 0x00eb4, 0x00ebc },
  { 0x00ec8, 0x00ece }, { 0x00f18, 0x00f19 }, { 0x00f35, 0x00f35 }, { 0x00f37, 0x00f37 }, { 0x00f39, 0x00f39 },
  { 0x00f3e, 0x00f3f }, { 0x00f71, 0x00f84 }, { 0x00f86, 0x00f87 }, { 0x00f8d, 0x00f97 }, { 0x00f99, 0x00fbc },
  { 0x00fc6, 0x00fc6 }, { 0x0102b, 0x0103e }, { 0x01056, 0x01059 }, { 0x0105e, 0x01060 }, { 0x01062, 0x01064 },
  { 0x01067, 0x0106d }, { 0x01071, 0x01074 }, { 0x01082, 0x0108d }, { 0x0108f, 0x0108f }, { 0x0109a, 0x0109d },
  { 0x01160, 0x011ff }, { 0x0135d, 0x0135f }, { 0x01712, 0x01715 }, { 0x01732, 0x01734 }, { 0x01752, 0x01753 },
  { 0x01772, 0x01773 }, { 0x017b4, 0x017d3 }, { 0x017dd, 0x017dd }, { 0x0180b, 0x0180f }, { 0x01885, 0x01886 },
  { 0x018a9, 0x018a9 }, { 0x01920, 0x0192b }, { 0x01930, 0x0193b }, { 0x01a17, 0x01a1b }, { 0x01a55, 0x01a5e },
  { 0x01a60, 0x01a7c }, { 0x01a7f, 0x01a7f }, { 0x01ab0, 0x01af0 }, { 0x01b00, 0x01b04 }, { 0x01b34, 0x01b44 },
  { 0x01b6b, 0x01b73 }, { 0x01b80, 0x01b82 }, { 0x01ba1, 0x01bad }, { 0x01be6, 0x01bf3 }, { 0x01c24, 0x01c37 },
  { 0x01cd0, 0x01cd2 }, { 0x01cd4, 0x01ce8 }, { 0x01ced, 0x01ced }, { 0x01cf4, 0x01cf4 }, { 0x01cf7, 0x01cf9 },
  { 0x01dc0, 0x01dff }, { 0x0200b, 0x0200f }, { 0x02028, 0x0202e }, { 0x02060, 0x0206f }, { 0x020d0, 0x020f0 },
  { 0x02cef, 0x02cf1 }, { 0x02d7f, 0x02d7f }, { 0x02de0, 0x02dff }, { 0x0302a, 0x0302f }, { 0x03099, 0x0309a },
  { 0x03164, 0x03164 }, { 0x0a66f, 0x0a672 }, { 0x0a674, 0x0a67d }, { 0x0a69e, 0x0a69f }, { 0x0a6f0, 0x0a6f1 },
  { 0x0a802, 0x0a802 }, { 0x0a806, 0x0a806 }, { 0x0a80b, 0x0a80b }, { 0x0a823, 0x0a827 }, { 0x0a82c, 0x0a82c },
  { 0x0a880, 0x0a881 }, { 0x0a8b4, 0x0a8c5 }, { 0x0a8e0, 0x0a8f1 }, { 0x0a8ff, 0x0a8ff }, { 0x0a926, 0x0a92d },
  { 0x0a947, 0x0a953 }, { 0x0a980, 0x0a983 }, { 0x0a9b3, 0x0a9c0 }, { 0x0a9e5, 0x0a9e5 }, { 0x0aa29, 0x0aa36 },
  { 0x0aa43, 0x0aa43 }, { 0x0aa4c, 0x0aa4d }, { 0x0aa7b, 0x0aa7d }, { 0x0aab0, 0x0aab0 }, { 0x0aab2, 0x0aab4 },
  { 0x0aab7, 0x0aab8 }, { 0x0aabe, 0x0aabf }, { 0x0aac1, 0x0aac1 }, { 0x0aaeb, 0x0aaef }, { 0x0aaf5, 0x0aaf6 },
  { 0x0abe3, 0x0abea }, { 0x0abec, 0x0abed }, { 0x0d7b0, 0x0d7ff }, { 0x0fb1e, 0x0fb1e }, { 0x0fe00, 0x0fe0f },
  { 0x0fe20, 0x0fe2f }, { 0x0feff, 0x0feff }, { 0x0ffa0, 0x0ffa0 }, { 0x0fff0, 0x0fffb }, { 0x101fd, 0x101fd },
  { 0x102e0, 0x102e0 }, { 0x10376, 0x1037a }, { 0x10a01, 0x10a03 }, { 0x10a05, 0x10a06 }, { 0x10a0c, 0x10a0f },
  { 0x10a38, 0x10a3a }, { 0x10a3f, 0x10a3f }, { 0x10ae5, 0x10ae6 }, { 0x10d24, 0x10d27 }, { 0x10d69, 0x10d6d },
  { 0x10eab, 0x10eac }, { 0x10ecb, 0x10ecf }, { 0x10ef0, 0x10eff }, { 0x10f46, 0x10f50 }, { 0x10f82, 0x10f85 },
  { 0x11000, 0x11002 }, { 0x11038, 0x11046 }, { 0x11070, 0x11070 }, { 0x11073, 0x11074 }, { 0x1107f, 0x11082 },
  { 0x110b0, 0x110ba }, { 0x110c2, 0x110c2 }, { 0x11100, 0x11102 }, { 0x11127, 0x11134 }, { 0x11145, 0x11146 },
  { 0x11173, 0x11173 }, { 0x11180, 0x11182 }, { 0x111b3, 0x111c0 }, { 0x111c9, 0x111cc }, { 0x111ce, 0x111cf },
  { 0x1122c, 0x11237 }, { 0x1123e, 0x1123e }, { 0x11241, 0x11241 }, { 0x112df, 0x112ea }, { 0x11300, 0x11303 },
  { 0x1133b, 0x1133c }, { 0x1133e, 0x11344 }, { 0x11347, 0x11348 }, { 0x1134b, 0x1134d }, { 0x11357, 0x11357 },
  { 0x11362, 0x11363 }, { 0x11366, 0x1136c }, { 0x11370, 0x11374 }, { 0x113b8, 0x113c0 }, { 0x113c2, 0x113c2 },
  { 0x113c5, 0x113c5 }, { 0x113c7, 0x113ca }, { 0x113cc, 0x113d0 }, { 0x113d2, 0x113d2 }, { 0x113e1, 0x113e2 },
  { 0x11435, 0x11446 }, { 0x1145e, 0x1145e }, { 0x114b0, 0x114c3 }, { 0x115af, 0x115b5 }, { 0x115b8, 0x115c0 },
  { 0x115dc, 0x115dd }, { 0x11630, 0x11640 }, { 0x116ab, 0x116b7 }, { 0x1171d, 0x1172b }, { 0x1182c, 0x1183a },
  { 0x11930, 0x11935 }, { 0x11937, 0x11938 }, { 0x1193b, 0x1193e }, { 0x11940, 0x11940 }, { 0x11942, 0x11943 },
  { 0x119d1, 0x119d7 }, { 0x119da, 0x119e0 }, { 0x119e4, 0x119e4 }, { 0x11a01, 0x11a0a }, { 0x11a33, 0x11a39 },
  { 0x11a3b, 0x11a3e }, { 0x11a47, 0x11a47 }, { 0x11a51, 0x11a5b }, { 0x11a8a, 0x11a99 }, { 0x11b60, 0x11b67 },
  { 0x11c2f, 0x11c36 }, { 0x11c38, 0x11c3f }, { 0x11c92, 0x11ca7 }, { 0x11ca9, 0x11cb6 }, { 0x11d31, 0x11d36 },
  { 0x11d3a, 0x11d3a }, { 0x11d3c, 0x11d3d }, { 0x11d3f, 0x11d45 }, { 0x11d47, 0x11d47 }, { 0x11d8a, 0x11d8e },
  { 0x11d90, 0x11d91 }, { 0x11d93, 0x11d97 }, { 0x11df0, 0x11df0 }, { 0x11ef3, 0x11ef6 }, { 0x11f00, 0x11f01 },
  { 0x11f03, 0x11f03 }, { 0x11f34, 0x11f3a }, { 0x11f3e, 0x11f42 }, { 0x11f5a, 0x11f5a }, { 0x13430, 0x13440 },
  { 0x13447, 0x13455 }, { 0x1611e, 0x1612f }, { 0x16af0, 0x16af4 }, { 0x16b30, 0x16b36 }, { 0x16f4f, 0x16f4f },
  { 0x16f51, 0x16f87 }, { 0x16f8f, 0x16f92 }, { 0x16fe4, 0x16fe4 }, { 0x16ff0, 0x16ff1 }, { 0x1bc9d, 0x1bc9e },
  { 0x1bca0, 0x1bca3 }, { 0x1cf00, 0x1cf2d }, { 0x1cf30, 0x1cf46 }, { 0x1d127, 0x1d128 }, { 0x1d165, 0x1d169 },
  { 0x1d16d, 0x1d182 }, { 0x1d185, 0x1d18b }, { 0x1d1aa, 0x1d1ad }, { 0x1d242, 0x1d244 }, { 0x1d250, 0x1d252 },
  { 0x1d25b, 0x1d25c }, { 0x1d25f, 0x1d25f }, { 0x1d280, 0x1d281 }, { 0x1da00, 0x1da36 }, { 0x1da3b, 0x1da6c },
  { 0x1da75, 0x1da75 }, { 0x1da84, 0x1da84 }, { 0x1da9b, 0x1da9f }, { 0x1daa1, 0x1daaf }, { 0x1e000, 0x1e006 },
  { 0x1e008, 0x1e018 }, { 0x1e01b, 0x1e021 }, { 0x1e023, 0x1e024 }, { 0x1e026, 0x1e02a }, { 0x1e08f, 0x1e08f },
  { 0x1e130, 0x1e136 }, { 0x1e2ae, 0x1e2ae }, { 0x1e2ec, 0x1e2ef }, { 0x1e4ec, 0x1e4ef }, { 0x1e5ee, 0x1e5ef },
  { 0x1e6e3, 0x1e6e3 }, { 0x1e6e6, 0x1e6e6 }, { 0x1e6ee, 0x1e6ef }, { 0x1e6f5, 0x1e6f5 }, { 0x1e8d0, 0x1e8d6 },
  { 0x1e944, 0x1e94a }, { 0xe0000, 0xe0fff }
};
// wide (2 column) characters: East Asian Wide/Fullwidth and emoji with emoji presentation
// (generated from Unicode 15.1, same as wcwidth() == 2)

static const nedUtf8Range_t m_aWide[] =
{
  { 0x01100, 0x0115f }, { 0x0231a, 0x0231b }, { 0x02329, 0x0232a }, { 0x023e9, 0x023ec }, { 0x023f0, 0x023f0 },
  { 0x023f3, 0x023f3 }, { 0x025fd, 0x025fe }, { 0x02614, 0x02615 }, { 0x02630, 0x02637 }, { 0x02648, 0x02653 },
  { 0x0267f, 0x0267f }, { 0x0268a, 0x0268f }, { 0x02693, 0x02693 }, { 0x026a1, 0x026a1 }, { 0x026aa, 0x026ab },
  { 0x026bd, 0x026be }, { 0x026c4, 0x026c5 }, { 0x026ce, 0x026ce }, { 0x026d4, 0x026d4 }, { 0x026ea, 0x026ea },
  { 0x026f2, 0x026f3 }, { 0x026f5, 0x026f5 }, { 0x026fa, 0x026fa }, { 0x026fd, 0x026fd }, { 0x02705, 0x02705 },
  { 0x0270a, 0x0270b }, { 0x02728, 0x02728 }, { 0x0274c, 0x0274c }, { 0x0274e, 0x0274e }, { 0x02753, 0x02755 },
  { 0x02757, 0x02757 }, { 0x02795, 0x02797 }, { 0x027b0, 0x027b0 }, { 0x027bf, 0x027bf }, { 0x02b1b, 0x02b1c },
  { 0x02b50, 0x02b50 }, { 0x02b55, 0x02b55 }, { 0x02e80, 0x02e99 }, { 0x02e9b, 0x02ef3 }, { 0x02f00, 0x02fd5 },
  { 0x02ff0, 0x03029 }, { 0x03030, 0x0303e }, { 0x03041, 0x03096 }, { 0x0309b, 0x030ff }, { 0x03105, 0x0312f },
  { 0x03131, 0x03163 }, { 0x03165, 0x0318e }, { 0x03190, 0x031e5 }, { 0x031ef, 0x0321e }, { 0x03220, 0x03247 },
  { 0x03250, 0x0a48c }, { 0x0a490, 0x0a4c6 }, { 0x0a960, 0x0a97c }, { 0x0ac00, 0x0d7a3 }, { 0x0f900, 0x0faff },
  { 0x0fe10, 0x0fe19 }, { 0x0fe30, 0x0fe52 }, { 0x0fe54, 0x0fe66 }, { 0x0fe68, 0x0fe6b }, { 0x0ff01, 0x0ff60 },
  { 0x0ffe0, 0x0ffe6 }, { 0x16fe0, 0x16fe3 }, { 0x16ff2, 0x16ff6 }, { 0x17000, 0x18cda }, { 0x18cff, 0x18d20 },
  { 0x18d80, 0x18df2 }, { 0x18e00, 0x19191 }, { 0x191a0, 0x191d2 }, { 0x1aff0, 0x1aff3 }, { 0x1aff5, 0x1affb },
  { 0x1affd, 0x1affe }, { 0x1b000, 0x1b128 }, { 0x1b132, 0x1b132 }, { 0x1b150, 0x1b152 }, { 0x1b155, 0x1b155 },
  { 0x1b164, 0x1b168 }, { 0x1b170, 0x1b2fb }, { 0x1d300, 0x1d356 }, { 0x1d360, 0x1d376 }, { 0x1f004, 0x1f004 },
  { 0x1f0cf, 0x1f0cf }, { 0x1f18e, 0x1f18e }, { 0x1f191, 0x1f19a }, { 0x1f1ae, 0x1f1ae }, { 0x1f1e6, 0x1f202 },
  { 0x1f210, 0x1f23b }, { 0x1f240, 0x1f248 }, { 0x1f250, 0x1f251 }, { 0x1f260, 0x1f265 }, { 0x1f300, 0x1f320 },
  { 0x1f32d, 0x1f335 }, { 0x1f337, 0x1f37c }, { 0x1f37e, 0x1f393 }, { 0x1f3a0, 0x1f3ca }, { 0x1f3cf, 0x1f3d3 },
  { 0x1f3e0, 0x1f3f0 }, { 0x1f3f4, 0x1f3f4 }, { 0x1f3f8, 0x1f43e }, { 0x1f440, 0x1f440 }, { 0x1f442, 0x1f4fc },
  { 0x1f4ff, 0x1f53d }, { 0x1f54b, 0x1f54e }, { 0x1f550, 0x1f567 }, { 0x1f57a, 0x1f57a }, { 0x1f595, 0x1f596 },
  { 0x1f5a4, 0x1f5a4 }, { 0x1f5fb, 0x1f64f }, { 0x1f680, 0x1f6c5 }, { 0x1f6cc, 0x1f6cc }, { 0x1f6d0, 0x1f6d2 },
  { 0x1f6d5, 0x1f6d9 }, { 0x1f6dc, 0x1f6df }, { 0x1f6eb, 0x1f6ec }, { 0x1f6f4, 0x1f6fc }, { 0x1f7da, 0x1f7da },
  { 0x1f7e0, 0x1f7eb }, { 0x1f7f0, 0x1f7f0 }, { 0x1f90c, 0x1f93a }, { 0x1f93c, 0x1f945 }, { 0x1f947, 0x1f9ff },
  { 0x1fa70, 0x1fa7c }, { 0x1fa80, 0x1fac6 }, { 0x1fac8, 0x1fac8 }, { 0x1facc, 0x1fadd }, { 0x1fadf, 0x1faeb },
  { 0x1faef, 0x1fafa }, { 0x20000, 0x2fffd }, { 0x30000, 0x3fffd }
};

/*-------------------------------------------------------------------------------------------------
  TRUE if cp is in the sorted range table
-------------------------------------------------------------------------------------------------*/
static bool_t NuInRanges(uint32_t cp, const nedUtf8Range_t *pRanges, unsigned nRanges)
{
  unsigned  lo = 0;
  unsigned  hi = nRanges;
  unsigned  mid;

  while(lo < hi)
  {
    mid = lo + (hi - lo) / 2;
    if(cp < pRanges[mid].first)
      hi = mid;
    else if(cp > pRanges[mid].last)
      lo = mid + 1;
    else
      return TRUE;
  }
  return FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Get the display width in columns of a Unicode code point. Terminals place characters on a fixed
  grid, so a character takes 0, 1 or 2 columns.

  - 0: combining marks, variation selectors (e.g. U+FE0F), zero-width space/joiner
  - 2: East Asian Wide and Fullwidth characters (CJK, Hangul, fullwidth ASCII) and emoji
  - 1: everything else, including ASCII, control characters, and invalid code points

  Note: a width 1 character followed by U+FE0F (emoji presentation) is drawn 2 columns wide by
  many terminals. See NedUtf8WidthAt().

  @ingroup  ned_utils
  @param    cp        Unicode code point

  @return   0, 1 or 2
*///-----------------------------------------------------------------------------------------------
unsigned NedUtf8CharWidth(nedKey_t cp)
{
  if(cp < 0x300)
    return 1;
  if(NuInRanges(cp, m_aZeroWidth, sizeof(m_aZeroWidth) / sizeof(m_aZeroWidth[0])))
    return 0;
  if(NuInRanges(cp, m_aWide, sizeof(m_aWide) / sizeof(m_aWide[0])))
    return 2;
  return 1;
}

/*!------------------------------------------------------------------------------------------------
  Get the display width in columns of the UTF-8 character at pData. Invalid UTF-8 bytes are 1
  column wide (ned shows them as '.'). A width 1 character followed by U+FE0F is 2 columns wide,
  as terminals draw e.g. U+26A0 U+FE0F as an emoji 2 columns wide.

  @ingroup  ned_utils
  @param    pData     pointer to 1 or more bytes
  @param    len       number of bytes available at pData

  @return   0, 1 or 2
*///-----------------------------------------------------------------------------------------------
unsigned NedUtf8WidthAt(const uint8_t *pData, long len)
{
  unsigned  n;
  unsigned  width;
  unsigned  nNext;

  n = NedUtf8CharLen(pData, len);
  if(n == 0)
    return 1;
  width = NedUtf8CharWidth(NedUtf8CharGet(pData));
  if(width == 1 && len > (long)n)
  {
    nNext = NedUtf8CharLen(pData + n, len - n);
    if(nNext == 3 && NedUtf8CharGet(pData + n) == 0xfe0f)
      width = 2;
  }
  return width;
}

/*!------------------------------------------------------------------------------------------------
  Return the case of the string. Examples are:

  lowercase, UPPERCASE, camelCase, MixedCase, snake_case, CONSTANT_CASE

  @param    pThis      pointer to data
  @param    pThat      pointer to data
  @param    len        length of data

  @return   0 if strings compare the same, -1 if pThis < pThat, 1 if pThis > pThat
*///-----------------------------------------------------------------------------------------------
nedStrCase_t NedStrIsCase(const char *sz)
{
  nedStrCase_t  strCase     = IS_LOWER_CASE;
  bool_t        fFirstLower = FALSE;    // lowercase, chamelCase
  bool_t        fHasLower   = FALSE;    // lowercase, camelCase, MixedCase, snake_case
  bool_t        fHasUpper   = FALSE;    // UPPERCASE, camelCase, MixedCase, CONSTANT_CASE
  bool_t        fHasSnake   = FALSE;    // snake_case, CONSTANT_CASE

  if(islower(*sz))
    fFirstLower = TRUE;

  while(*sz)
  {
    if(islower(*sz))
      fHasLower = TRUE;
    else if(isupper(*sz))
      fHasUpper = TRUE;
    else if(*sz == '_')
      fHasSnake = TRUE;
    ++sz;
  }

  if(fHasSnake)
  {
    if(!fHasLower)
      strCase = IS_CONSTANT_CASE;
    else
      strCase = IS_SNAKE_CASE;
  }
  else
  {
    if(fHasLower && fHasUpper)
    {
      if(fFirstLower)
        strCase = IS_CAMEL_CASE;
      else
        strCase = IS_MIXED_CASE;
    }
    else if(fHasUpper)
      strCase = IS_UPPER_CASE;
    else
      strCase = IS_LOWER_CASE;
  }

  return strCase;
}

/*!------------------------------------------------------------------------------------------------
  Convert string to the new case. Note that some cases don't convert well. For example, lowercase
  can't convert to camelCase, but can to UPPERCASE. Converting from MixedCase to lowercase is a
  one way street (can't convert back), as the string no longer indicates words within the string.

  case are: lower, UPPER, camelCase, MixedCase, snake_case, CONSTANT_CASE

  @param    szNew       pointer to asciiz string to convert to
  @param    szOld       pointer to asciiz string to convert from
  @param    maxLen      maxLen of dst string (may grow from old if snake_case)
  @param    strCase     new case desired (e.g. IS_CAMEL_CASE)

  @return   length of new string
*///-----------------------------------------------------------------------------------------------
size_t NedStrToCase(char *szNew, const char *szOld, size_t maxLen, nedStrCase_t strCase)
{
  size_t        len         = 0;
  bool_t        fFirstChar  = TRUE;  // first alpha character
  nedStrCase_t  oldCase     = NedStrIsCase(szOld);

  // nothing to do
  if(oldCase == strCase)
    return strlen(szOld);

  // handle lower and UPPER case as they are easy, so is CONSTANT_CASE to CONSTANT_CASE
  if(strCase == IS_LOWER_CASE || strCase == IS_UPPER_CASE)
  {
    while(*szOld && len < maxLen)
    {
      // remove underscores for lower and UPPER cases
      if(*szOld != '_')
      {
        *szNew = (strCase == IS_LOWER_CASE) ? tolower(*szOld) : toupper(*szOld);
        ++szNew;
        ++len;
      }
      ++szOld;
    }
  }

  // must be camelCase, MixedCase, snake_case, CONSTANT_CASE
  else
  {
    while(*szOld && len < maxLen)
    {
      // first alpha char is special on camelCase
      if(fFirstChar && isalpha(*szOld))
      {
        if(strCase == IS_CAMEL_CASE || strCase == IS_SNAKE_CASE)
          *szNew = tolower(*szOld);
        else
          *szNew = toupper(*szOld);
        fFirstChar = FALSE;
      }

      else
      {
        // on snake_case or CONSTANT_CASE word separator
        if(*szOld == '_')
        {
          if(strCase == IS_SNAKE_CASE || strCase == IS_CONSTANT_CASE)
            *szNew = *szOld;

          // remove _ and make 1st char of Word uppercase for cameCase and MixedCase
          else 
          {
            ++szOld;
            *szNew = toupper(*szOld);
          }
        }

        // on a camelCase or MixedCase word separator
        else if(isupper(*szOld) && (oldCase != IS_CONSTANT_CASE))
        {
          if(strCase == IS_SNAKE_CASE || strCase == IS_CONSTANT_CASE)
          {
            *szNew++ = '_';
            ++len;
            if(len < maxLen)
              *szNew = (strCase == IS_SNAKE_CASE) ? tolower(*szOld) : *szOld;
          }
          else
            *szNew = *szOld;
        }

        // normal (not 1st) character in word, always lower unless CONSTANT_CASE
        else
        {
          if(strCase == IS_CONSTANT_CASE)
            *szNew = toupper(*szOld);
          else
            *szNew = tolower(*szOld);
        }
      }
      ++szNew;
      ++szOld;
      ++len;
    }
  }

  // add terminating NUL if room
  if(len < maxLen)
    *szNew = '\0';

  return len;
}

/*!------------------------------------------------------------------------------------------------
  From the time parameter, get date/time in ISO 8601 string form. Example: "2019-12-18T14:58:01".
  Local time only. Knows nothing about time zones. Returns separate static string from
  NedStrDateTimeCur()

  @param    time      current date/time in time_t format (see <time.h>)
  @return   pointer to static date/time string built from time_t
*///-----------------------------------------------------------------------------------------------
const char * NedStrDateTime(time_t time)
{
  struct tm  *pInfo;
  static char szDateTime[80];

  pInfo = localtime(&time);
  snprintf(szDateTime, sizeof(szDateTime), "%04i-%02i-%02iT%02i:%02i:%02i",
          1900+pInfo->tm_year, pInfo->tm_mon+1, pInfo->tm_mday, 
          pInfo->tm_hour,pInfo->tm_min,pInfo->tm_sec);
  return (const char *)szDateTime;
}

/*!------------------------------------------------------------------------------------------------
  Get the current date/time in ISO 8601 form "2019-10-23T08:15:30". Local time only. Knows
  nothing about time zones. Returns separate static string from NedStrDateTime()

  @return   pointer to static date/time string
*///-----------------------------------------------------------------------------------------------
const char * NedStrDateTimeCur(void)
{
  time_t      t;
  struct tm  *pInfo;
  static char szDateTime[80];

  time(&t);
  pInfo = localtime(&t);
  snprintf(szDateTime, sizeof(szDateTime), "%04i-%02i-%02iT%02i:%02i:%02i",
          1900+pInfo->tm_year, pInfo->tm_mon+1, pInfo->tm_mday, 
          pInfo->tm_hour,pInfo->tm_min,pInfo->tm_sec);
  return (const char *)szDateTime;
}

/*!------------------------------------------------------------------------------------------------
  Returns the user home folder name (from environment $HOME). For use with '~' in filenames.

  @return   Returns name. 
*///-----------------------------------------------------------------------------------------------
const char * NedStrHomeFolder(void)
{
  return getenv("HOME");
}

/*!------------------------------------------------------------------------------------------------
  Finds the last slash in a full path (e.g. /file/path/name, find "/name"). Works with slashes
  and backslashes.

  @param       szFullPath    pointer to a file or dir path (relative or absolute).

  @return   Returns last slash/backslash
*///-----------------------------------------------------------------------------------------------
const char * NedStrLastSlash(const char *szFullPath)
{
  const char *sz          = szFullPath;
  const char *szLastSlash = NULL;

  sz = szFullPath;
  while(sz && *sz)
  {
    if((*sz == '/') || (*sz == '\\'))
      szLastSlash = sz;
    ++sz;
  }

  return szLastSlash;
}

/*!------------------------------------------------------------------------------------------------
  Finds the previous slash in a full path. Example:

  if full path is "/Users/drewg/Work/Git/filename.c", and psz is on "filename.c", would return
  "Git/filename.c", one slash back.

  Behavior is undefined if psz does not point into szFullPath string.

  @param       szFullPath    pointer to a file or dir path (relative or absolute).
  @param       psz           pointer to any part of szFullPath.

  @return   Returns last slash/backslash
*///-----------------------------------------------------------------------------------------------
const char *NedStrPrevSlash(const char *szFullPath, const char *psz)
{
  bool_t    fFoundSlash = FALSE;

  while(TRUE)
  {
    if((*psz == '/') || (*psz == '\\'))
    {
      if(fFoundSlash)
      {
        psz = psz + 1;
        break;
      }
      else
        fFoundSlash = TRUE;
    }
    if(psz <= szFullPath)
      break;
    --psz;;
  }

  return psz;
}

/*!------------------------------------------------------------------------------------------------
  Get the very last character of this string

  @param      szStr       Pointer to string

  @return   Return NULL if character not found, or ptr to character if found.
*///-----------------------------------------------------------------------------------------------
char NedStrLastChar(const char *szStr)
{
  char    c = '\0';
  size_t  len;

  len = strlen(szStr);
  if(len)
    c = szStr[len - 1];

  return c;
}

/*!------------------------------------------------------------------------------------------------
  Finds the last occurence of the character.

  @param      szStr       Pointer to string
  @param      c           character to search for

  @return   Return NULL if character not found, or ptr to character if found.
*///-----------------------------------------------------------------------------------------------
const char *NedStrLastCharOf(const char *szStr, char c)
{
  const char *psz = NULL;

  if(szStr && c)
  {
    while(*szStr)
    {
      if(*szStr == c)
        psz = szStr;
      ++szStr;
    }
  }
  return psz;
}


/*!------------------------------------------------------------------------------------------------
  Finds the name part of a full path (e.g. /file/path/name, finds "name"). This is a string only
  manipulation.

  Examples:

      This finds                                 | That
      ------------------------------------------ | ------------
      ~/Work/myfile.c                            | myfile.c
      C:\work\things\hello.py                    | hello.py
      myfile.c                                   | myfile.c
      /dir/only/                                 | "" (empty string)
      .                                          | "" (empty string)
      ..                                         | "" (empty string)

  @param       szFullPath    pointer to a file or dir path (relative or absolute).

  @return   Returns name. 
*///-----------------------------------------------------------------------------------------------
const char * NedStrNameOnly(const char *szFullPath)
{
  const char *pszName;
  const char *pszLastSlash;

  // finds the last slash, if no slash return name only
  pszLastSlash = NedStrLastSlash(szFullPath);
  if(strcmp(szFullPath, ".") == 0 || strcmp(szFullPath, "..") == 0)
    pszName = &szFullPath[strlen(szFullPath)];
  else if(pszLastSlash == NULL)
    pszName = szFullPath;
  else
    pszName = (pszLastSlash + 1);
  return pszName;
}

/*!------------------------------------------------------------------------------------------------
  Similar to NedStrNameOnly(), but finds the name of the file or directory, without the path part

  Examples:

      This becomes                               | That
      ------------------------------------------ | ------------
      ~/Work/myfile.c                            | myfile.c
      C:\work\things\hello.py                    | hello.py
      myfile.c                                   | myfile.c
      /dir/only/                                 | "only/"
      .                                          | "."
      ..                                         | ".."

  @param       szFullPath    pointer to a file or dir path (relative or absolute).

  @return   Returns name or dir part of string
*///-----------------------------------------------------------------------------------------------
const char *NedStrNameDirOk(const char *szFullPath)
{
  const char *pszName;
  const char *pszPrevSlash  = NULL;
  const char *pszSlash      = NULL;
  const char *psz;

  if(strcmp(szFullPath, ".") == 0 || strcmp(szFullPath, "..") == 0)
    pszName = szFullPath;
  else
  {
    psz = szFullPath;
    while(psz && *psz)
    {
      if(*psz == '/' || *psz == '\\')
      {
        if(pszSlash)
          pszPrevSlash = pszSlash;
        pszSlash = psz;
      }
      ++psz;
    }

    if(pszSlash == NULL)
      pszName = szFullPath;
    else if(pszSlash[1] == '\0')
    {
      if(pszPrevSlash)
        pszName = pszPrevSlash + 1;
      else
        pszName = szFullPath;
    }
    else
      pszName = pszSlash + 1;
  }

  return pszName;
}

/*!------------------------------------------------------------------------------------------------
  Assumes it's a folder if it ends in a slash or is "." or ".."

  Examples:

      This finds                                 | That
      ------------------------------------------ | ------------
      ~/Work/myfile.c                            | NULL
      /dir/only/                                 | "only/"
      .                                          | "."
      ..                                         | ".."

  @param       szPath    pointer to a file or dir path (relative or absolute).

  @return   TRUE if this is a directory
*///-----------------------------------------------------------------------------------------------
bool_t NedStrIsFolder(const char *szPath)
{
  const char *psz;
  if(strcmp(szPath, ".") == 0 || strcmp(szPath, "..") == 0)
    return TRUE;
  else
  {
    psz = NedStrLastSlash(szPath);
    if(psz && psz[1] == '\0')
      return TRUE;
  }
  return FALSE;
}


/*!------------------------------------------------------------------------------------------------
  Finds the file extension given a asciiz filename.

  Examples:

      This finds        | That
      ----------------- | ------------
      myfile.c          | .c
      hello.py          | .py
      file.what.hpp     | .hpp
      makefile          | NULL

  @param       szFilename    pointer to filename string

  @return   Returns pointer to the file extension, which may be NULL if no extension
*///-----------------------------------------------------------------------------------------------
const char *NedStrExt(const char *szFilename)
{
  return NedStrLastCharOf(NedStrNameOnly(szFilename), '.');
}

/*!------------------------------------------------------------------------------------------------
  Gets a dir out of a full path (e.g. /file/path/name, gets "/file/path/"). Not thread or reuse
  safe (uses static buffer). Does not check for actual existence path. This is a string
  manipulation only. Limited to strs < PATH_MAX.

  Examples:

      This becomes                               | That
      ------------------------------------------ | ------------
      ~/Work/myfile.c                            | ~/Work/
      /Users/drewgislason/Git/ned/src/NedFile.c" | /Users/drewgislason/Git/ned/src/
      C:\work\things\hello.py                    | C:/work/things/
      myfile.c                                   | "" (empty)
      .../too long path/...                      | "" (empty)

  @param       szFullPath    pointer to a file or dir path (relative or absolute).

  @return   Returns path without filename.
*///-----------------------------------------------------------------------------------------------
const char * NedStrDirOnly(const char *szFullPath)
{
  static char   szDir[PATH_MAX];
  const char   *sz;
  unsigned      len = 0;

  FlyAssertDbg(szFullPath);

  // no dir part
  sz = NedStrNameOnly(szFullPath);
  if(sz != szFullPath)
  {
    len = (unsigned)(sz - szFullPath);
    if(len < PATH_MAX)
      memcpy(szDir, szFullPath, len);
    else
      len = 0;
  }
  szDir[len] = '\0';

  return szDir;
}

/*!------------------------------------------------------------------------------------------------
  Converts from the ~/ home character to the actual home folder (from environment $HOME). This is
  a string manipulation only. Limited to strs < PATH_MAX. As '~' is a legal filename character,
  only converts anything if string starts wtih "~/".

  Examples:

      This becomes        | That
      ------------------- | ------------
      ~/Work/myfile.c     | /Users/drewgislason/Work/myfile.c
      ~myfile.c           | ~myfile.c

  @param       szFullPath    pointer to a file or dir path, relative or absolute.

  @return   Returns path without filename.
*///-----------------------------------------------------------------------------------------------
const char *NedStrHomePath(const char *szFullPath)
{
  const char   *sz;

  FlyAssertDbg(szFullPath);

  if(szFullPath && (*szFullPath == '~') && (szFullPath[1] == '/'))
  {
    sz = NedStrHomeFolder();
    strcpy(szNedUtilPath, sz ? sz : "");
    strcat(szNedUtilPath, szFullPath + 1);
    szFullPath = szNedUtilPath;
  }

  return szFullPath;
}

/*!------------------------------------------------------------------------------------------------
  Gets a dir out of a full path (e.g. /file/path/name, gets "/file/path/"), but also convert the 
  home folder '~' if present to actual folder. Not thread or reuse safe (uses static buffer). Does
  not check for actual existence path. This is a string manipulation only. Limited to
  strs < PATH_MAX.

  Examples:

      This becomes                               | That
      ------------------------------------------ | ------------
      ~                                          | /Users/drewg/
      ~/Work/myfile.c                            | /Users/drewg/Work/
      /Users/drewgislason/Git/ned/src/NedFile.c  | /Users/drewg/Git/ned/src/
      C:\work\things\hello.py                    | C:/work/things/
      myfile.c                                   | "" (empty)
      .                                          | .
      ..                                         | ..

  @param       szFullPath    pointer to a file or dir path (relative or absolute).

  @return   Returns path without filename.
*///-----------------------------------------------------------------------------------------------
const char *NedStrDirOnlyHome(const char *szFullPath)
{
  static char   szDir[PATH_MAX];
  const char   *sz;
  unsigned      len       = 0;
  bool_t        lenHome   = 0;

  FlyAssertDbg(szFullPath);

  // if no dir part, return empty dir string
  sz = NedStrNameOnly(szFullPath);
  if(sz != szFullPath)
  {
    // if home folder, we'll be adding that in
    if(*szFullPath == '~')
    {
      lenHome = strlen(NedStrHomeFolder());
      ++szFullPath;
    }

    len = (unsigned)(sz - szFullPath);
    if(len + lenHome < PATH_MAX)
    {
      if(lenHome)
        memcpy(szDir, NedStrHomeFolder(), lenHome);
      memcpy(&szDir[lenHome], szFullPath, len);
      len += lenHome;
    }
    else
      len = 0;
  }
  szDir[len] = '\0';

  return szDir;
}

/*!------------------------------------------------------------------------------------------------
  Gets a name that will fit into the width. Only includes (partial) path if the name is not unique
  in the list of files. Width must be < PATH_MAX.

  Not thread safe.

  Examples with /users/drewg/folder/file.c:

      /Users/drewgislason/folder/file.c      width 50
      ...er/file.c                           width 12

  @param    szFullPath    pointer to a file or dir path (relative or absolute).
  @param    width         visible width of string (needs +1 char for '\0')

  @return   A pointer to a static string that fits in the width
*///-----------------------------------------------------------------------------------------------
const char * NedStrFitName(const char *szFullPath, unsigned width)
{
  static char   szTmpName[PATH_MAX];
  const char   *szFitName;
  unsigned      len;

  FlyAssertDbg(szFullPath);

  // don't allow too large of a width
  if(width > PATH_MAX-1)
    width = PATH_MAX-1;

  len = strlen(szFullPath);
  if(len <= width)
  {
    strcpy(szTmpName, szFullPath);
  }
  else
  {
    if( width > sizeof(szTmpName) - 1 )
      width = sizeof(szTmpName) - 1;
    if(width > 3)
      len = width - 3;
    else
      len = width;
    szFitName = &szFullPath[strlen(szFullPath) - len];
    if(width < 4)
    {
      memcpy(szTmpName, "...", width);
      szTmpName[width] = '\0';
    }
    else
    {
      strcpy(szTmpName, "...");
      memcpy(&szTmpName[3], szFitName, len);
      szTmpName[3+len] = '\0';
    }
    szFitName = szTmpName;
  }

  return szTmpName;
}


/*!------------------------------------------------------------------------------------------------
  Append the filename to the path. String manipulation only. If returns FALSE (too long), then
  szPath is unchanged. Uses PATH_MAX as maximum size.

  Examples: "~","file.c" becomes "~/file.c"

  @param    szPath    pointer to path string to have name appended
  @param    szName    pointer to filename string
  @return   FALSE if string(s) too long for a path
*///-----------------------------------------------------------------------------------------------
bool_t NedStrAppendName(char *szPath, const char *szName)
{
  unsigned    len;

  if(strlen(szPath) + strlen(szName) + 1 > PATH_MAX)
    return FALSE;

  len = strlen(szPath);
  if(len > 0 && ((szPath[len-1] != '/') && (szPath[len-1] != '\\')))
    strcat(szPath, "/");
  strcat(szPath, szName);

  return TRUE;
}

/*!------------------------------------------------------------------------------------------------
  is the memory filled with the byte?

  @param    s         pointer to array
  @param    c         byte (0-255)
  @param    n         length of array

  @return   TRUE if filled (or n==0), FALSE if not.
*///-----------------------------------------------------------------------------------------------
bool_t memisfilled(const void *s, int c, size_t n)
{
  const uint8_t  *p  = s;
  uint8_t         fc = c;   // fill char

  while(s != NULL && n)
  {
    --n;
    if(*p != fc)
      return FALSE;
    ++p;
  }
  return TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Search backward in array for the character as some C environments don't have memrchr().

  @param    s         pointer to array
  @param    c         byte (0-255)
  @param    n         length of array

  @return   ptr to c if found, NULL if not
*///-----------------------------------------------------------------------------------------------
void * NedMemRChr(const void *s, int c, size_t n)
{
  const uint8_t  *p;
  uint8_t         byte = (uint8_t)c;
  bool_t          fFound = FALSE;

  // no length, no string, not found
  if((n < 1) || (s==NULL))
    return NULL;

  p = (uint8_t *)s + (n-1);
  while(TRUE)
  {
    if(*p == byte)
    {
      fFound = TRUE;
      break;
    }
    if(p == s)
      break;
    --p;
  }

  return (fFound ? (void *)p : NULL);
}

/*!------------------------------------------------------------------------------------------------
  Compare 2 strings, case insensitive, as some C environments don't have memicmp().

  @param    pThis      pointer to data
  @param    pThat      pointer to data
  @param    len        length of data

  @return   0 if strings compare the same, -1 if pThis < pThat, 1 if pThis > pThat
*///-----------------------------------------------------------------------------------------------
int NedMemICmp(const void *pThis, const void *pThat, size_t len)
{
  const uint8_t   *pStr1 = pThis;
  const uint8_t   *pStr2 = pThat;

  while(len)
  {
    if(toupper(*pStr1) < toupper(*pStr2))
      return -1;
    else if(toupper(*pStr1) > toupper(*pStr2))
      return 1;
    ++pStr1;
    ++pStr2;
    --len;
  }
  return 0;
}

/*!------------------------------------------------------------------------------------------------
  Search string for character, case insensitive.

  @param    pThis      pointer to data
  @param    pThat      pointer to data
  @param    len        length of data

  @return   0 if strings compare the same, -1 if pThis < pThat, 1 if pThis > pThat
*///-----------------------------------------------------------------------------------------------
char * NedStrIChr(const char *sz, int c)
{
  char * szFound = NULL;
  while(sz && *sz)
  {
    if(toupper(c) == toupper(*sz))
    {
      szFound = (char *)sz;
      break;
    }
    ++sz;
  }
  return szFound;
}

/*!------------------------------------------------------------------------------------------------
  Like strncpy(), but resulting string is always '\0' terminated.

  @param    szDst     pointer to destination string
  @param    szSrc     pointer to source string
  @param    sizeDst   size of destination string

  @return   length of szDst (may be 0)
*///-----------------------------------------------------------------------------------------------
size_t NedStrZCpy(char *szDst, const char *szSrc, size_t sizeDst)
{
  strncpy(szDst, szSrc, sizeDst);
  szDst[sizeDst - 1] = '\0';
  return strlen(szDst);
}

/*!------------------------------------------------------------------------------------------------
  Insert a substring. Resulting string is always '\0' terminated. May truncate right size of
  szDst string. May copy only some of szSrc string, if too long.

  Example: szDst="ac", offset=1, sizeDst=5, szSrc="b", reesults in szDst="abc", return 1

  @param    szDst     pointer to destination string (szDst MUST be n+1 in size)
  @param    offset    0-n
  @param    sizeDst   size of destination string
  @param    szSrc     pointer to source string

  @return   length pasted
*///-----------------------------------------------------------------------------------------------
size_t NedStrIns(char *szDst, size_t offset, size_t sizeDst, const char *szSrc)
{
  size_t  lenDst;
  size_t  lenPaste = 0;
  size_t  lenMove;

  // nothing to do if bad input parameters
  if(sizeDst > 0 && offset < sizeDst)
  {
    // keep lenDst in valid range
    lenDst = strlen(szDst);
    if(lenDst >= sizeDst)
    {
      lenDst = sizeDst - 1;
      szDst[lenDst] = '\0';
    }

    // keep offset in valid range
    if(offset > lenDst)
      offset = lenDst;

    // keep paste len in valid range
    lenPaste = strlen(szSrc);
    if(offset + lenPaste >= sizeDst)
      lenPaste = (sizeDst - offset) - 1;

    if(lenPaste)
    {
      // make room for paste if offset in middle of string
      if(offset + lenPaste < sizeDst - 1)
      {
        lenMove = lenDst - offset;
        if(offset + lenPaste + lenMove >= sizeDst)
          lenMove = sizeDst - (offset + lenPaste);
        memmove(&szDst[offset], &szDst[offset + lenPaste], lenMove + 1);
      }

      // paste is large enough, right-hand side is truncated
      else
        szDst[sizeDst - 1] = '\0';

      memcpy(&szDst[offset], szSrc, lenPaste);
    }
  }

  return lenPaste;
}

/*!------------------------------------------------------------------------------------------------
  Converts wide character to UTF-8 string, for example, 0x2020 (dagger) is "/xE2/x80/xA0". Note the
  string is global, so use immediately, or copy to something else. Guaranteed to be 5 bytes or
  less. Includes NUL at end of string.

  00000000 -- 0000007F:   0xxxxxxx
  00000080 -- 000007FF:   110xxxxx 10xxxxxx
  00000800 -- 0000FFFF:   1110xxxx 10xxxxxx 10xxxxxx
  00010000 -- 001FFFFF:   11110xxx 10xxxxxx 10xxxxxx 10xxxxxx

  @param    pThis      pointer to data

  @return   pointer to utf asciiz string for wide-character (html entity) c.
*///-----------------------------------------------------------------------------------------------
const char * NedWCharToUtf8(uint16_t c)
{
  static uint8_t sz[5];
  if(c <= 0x7f)
  {
    sz[0] = (uint8_t)c;
    sz[1] = '\0';
  }
  else if(c <= 0x7ff)
  {
    sz[0] = (uint8_t)(0xc0 | ((c >> 6) & 0x1f));
    sz[1] = (uint8_t)(0x80 | (c & 0x3f));
    sz[2] = '\0';
  }
  else if(c <= 0xffff)
  {
    sz[0] = (uint8_t)(0xe0 | ((c >> 12) & 0x0f));
    sz[1] = (uint8_t)(0x80 | ((c >> 6)  & 0x3f));
    sz[2] = (uint8_t)(0x80 | (c & 0x3f));
    sz[3] = '\0';
  }
  else
  {
    sz[0] = (uint8_t)(0xf0 | ((c >> 18) & 0x07));
    sz[1] = (uint8_t)(0x80 | ((c >> 12) & 0x3f));
    sz[2] = (uint8_t)(0x80 | ((c >> 6)  & 0x3f));
    sz[3] = (uint8_t)(0x80 | (c & 0x3f));
    sz[4] = '\0';
  }
  return (const char *)sz;
}

/*!------------------------------------------------------------------------------------------------
  Transforms string segment to single line paragraphs. Removes any extra spaces.

  input:  " a  string\nof things\n\n  lifts   a\n   wing "
  output: "a string of things\nlifts a wing"

  input:  "string here  \n\n\n   "
  output: "string here\n"

  @param    pData   an array of nedChars that will be modified (may be shorter, never longer)
  @param    len     length to string segment

  @return   new length (same or shorter, could be 0)
*///-----------------------------------------------------------------------------------------------
size_t NedMemRemoveExtraSpaces(nedChar_t *pData, size_t len)
{
  // nedChar_t  *pDataOrg = pData;
  nedChar_t  *p;
  size_t      nSpaces;
  size_t      nLfs;             // linendings, \n or \r\n
  size_t      i;
  bool_t      fEdge = TRUE;

  // NedLogDump(pDataOrg, len, 16, 2);

  i = 0;
  while(i < len)
  {
    // count spaces and linefeeds
    nSpaces = 0;
    nLfs    = 0;
    if(NedCharType(*pData) == IS_SPACE || *pData == '\n')
    {
      // count spaces and line feeds (we may remove some or all)
      p = pData;
      while((i + nSpaces < len) && (NedCharType(*p) == IS_SPACE || *p == '\n'))
      {
        if(*p == '\n')
          ++nLfs;
        ++nSpaces;    // '\n', '\t' and ' ' are all considered spaces
        ++p;
      }

      // for end of string, same as start of string, delete all spaces
      if(i + nSpaces >= len)
        fEdge = TRUE;

      // NedLogPrintf("i %zu, len %zu, nSpaces %zu, nLfs %zu, fEdge %u\n", i, len, nSpaces, nLfs, fEdge);
    }

    // transform the string
    if(nSpaces > 0)
    {
      // for multiple '\n', always leave one '\n'
      // at start/end of sting, delete all spaces, but in the middle leave 1
      if(nLfs > 1)
        fEdge = FALSE;
      if(!fEdge)
        --nSpaces;

      // remove all extra spaces and fill in space
      if(nSpaces)
      {
        memmove(pData, pData + nSpaces, (len - i) - nSpaces);
        len -= nSpaces;

      }

      if(!fEdge)
      {
        *pData = (nLfs > 1) ? '\n' : ' ';
        ++pData;
        ++i;
      }

      // NedLogDump(pDataOrg, len, 16, 2);

    }

    else
    {
      ++i;
      ++pData;
    }

    fEdge = FALSE;
  }

  return len;
}

/*!------------------------------------------------------------------------------------------------
  Determine where to wrap. Assumes pLine stirng is at least width in length

  1. Always at least 1 word
  2. Stops at \n
  3. Stops at space following word
  4. Stops at len

  Examples:

  @param pLine       pointer to start of line
  @param len         length of string (1-n)
  @param wrapWidth   length to wrap (1-n)
  @param pThisLen    pointer to receive actual line length
  @return   position at where to wrap
*///-----------------------------------------------------------------------------------------------
size_t NedMemFindWrap(const nedChar_t *pLine, size_t len, size_t wrapWidth)
{
  const nedChar_t  *p;
  const nedChar_t  *pLastWord = NULL;
  size_t            i;

  p = pLine;
  for(i=0; i < len; ++i)
  {
    if(NedCharType(*p) == IS_SPACE || NedCharType(*p) == IS_LF)
    {
      if(i > wrapWidth)
      {
        if(pLastWord)
          i = (size_t)(pLastWord - pLine);
        else
          i = (size_t)(p - pLine);
        break;
      }
      else if(NedCharType(*p) == IS_LF)
      {
        i = (size_t)(p - pLine);
        break;
      }

      pLastWord = p;
    }
    ++p;
  }

  return i;
}

/*!------------------------------------------------------------------------------------------------
  Find difference in 2 strings. Points out position where they differ

  @param  szThis    pointer to string
  @param  szThat    pointer to 2nd string
  @param  n         length to check
  @return position where there is difference, or n if no difference
*///-----------------------------------------------------------------------------------------------
size_t NedStrWhereDiff(char *szThis, char *szThat, size_t n)
{
  size_t    i;

  for(i=0; i < n; ++i)
  {
    if(*szThis != *szThat)
      break;
    ++szThis;
    ++szThat;
  }
  return i;
}

/*!------------------------------------------------------------------------------------------------
  Dump a single line (up to 16 bytes). The string must be NED_CHAR_DUMNP_LINE_LEN characters to
  hold the whole dump line

    00008050  01 02 00 00 00 5f 70 72  69 6e 74 66 00 00 00 00  |....._printf....|
    00008290  12                                                |.|

  @param  szDst     ptr to string that will contain dump chars
  @param  addr      address to display for that line
  @param  pData     pointer to uint8_t data
  @param  len       length of pData
  @return total strlen of output string in szDst
*///-----------------------------------------------------------------------------------------------
unsigned NedCharDumpLine(char *szDst, long addr, uint8_t *pData, unsigned len)
{
  unsigned    i;
  int         offset;

  offset = sprintf(szDst, "%08lx  ", addr);
  for(i=0; i < NED_CHAR_DUMP_COLS; ++i)
  {
    if(i < len)
      offset += sprintf(&szDst[offset], "%s%02x ", (i == 8) ? " " : "", pData[i]);
    else
      offset += sprintf(&szDst[offset], "%s   ", (i == 8) ? " " : "");
  }
  offset += sprintf(&szDst[offset], " |");
  for(i=0; i < NED_CHAR_DUMP_COLS; ++i)
  {
    if(i < len)
      szDst[offset++] = isprint(pData[i]) ? (char)(pData[i]) : '.';
  }
  offset += sprintf(&szDst[offset], "|\n");

  return offset;
}

/*!------------------------------------------------------------------------------------------------
  Allocate a copy of the array of strings on the heap. Input may be a hard-coded array of strings,
  local strings, etc.... Note: the array of strings can be "empty" by having the 1st element be
  NULL.

  @param  asz       a valid, NULL terminated array of strings
  @return an allocated array of strings, which may have no strings, just the terminating NULL
*///-----------------------------------------------------------------------------------------------
char **NedUtilStrArrayCopy(const char **asz)
{
  size_t      i;
  size_t      numElem;
  size_t      sizeOf;
  char      **ppChars = NULL;
  char       *psz;

  // calculate memory needed
  FlyAssertDbg(asz);
  numElem = NedUtilStrArrayNumElem(asz);
  sizeOf  = NedUtilStrArraySizeOf(asz);

  // allocate the memory of asz was valid
  if(numElem)
    ppChars = NedUtilStrArrayMalloc(numElem, sizeOf);

  // fill in the newly allocated memory with a copy of text from asz
  if(ppChars)
  {
    psz = NedUtilStrArrayText((const char **)ppChars);
    for(i = 0; asz[i]; ++i)
    {
      ppChars[i] = psz;
      strcpy(psz, asz[i]);
      psz += strlen(asz[i]) + 1;
    }
  }

  return ppChars;
}

/*!------------------------------------------------------------------------------------------------
  Free the strings created by NedUtilStrArrayMalloc()

  @param  asz      a valid, NULL terminated array of strings
  @return a memory location 
*///-----------------------------------------------------------------------------------------------
void NedUtilStrArrayFree(const char **asz)
{
  if(asz)
    free(asz);
}

/*!------------------------------------------------------------------------------------------------
  Compare two string arrays. Doesn't care if they are hard-coded or allocated on heap. Stops of
  1st string that is different.

  @param  aszThis      a valid, NULL terminated array of strings
  @param  aszThat      a valid, NULL terminated array of strings
  @return -1 if this less than that, 0 if equal, 1 if greater than
*///-----------------------------------------------------------------------------------------------
int NedUtilStrArrayCmp(const char **aszThis, const char **aszThat)
{
  unsigned    i;
  int         ret = 0;

  for(i=0; (ret == 0) && aszThis[i] && aszThat[i]; ++i)
  {
    ret = strcmp(aszThis[i], aszThat[i]);
  }

  if(ret == 0)
  {
    if(aszThis[i] != NULL)
      ret = 1;
    else if(aszThat[i] != NULL)
      ret = -1;
  }
  if(ret > 0)
    ret = 1;
  if(ret < 0)
    ret = -1;

  return ret;
}

/*!------------------------------------------------------------------------------------------------
  Allocate space for an array of strings with enough room for all the text, as specified by sizeOf.
  Example:

  char    **asz;
  char     *psz;
  size_t    i;
  const    *aStrings[] = { "alpha", "beta", "gamma", NULL };

  asz = NedUtilStrArrayMalloc(NedUtilStrArrayNumElem(aStrings), NedUtilStrArraySizeOf(aStrings));
  if(asz)
  {
    psz = NedUtilStrArrayText(asz);
    for(i = 0; i < NumElements(aStrings) - 1; ++i)
    {
      asz[i] = psz;
      strcpy(asz[i], aStrings[i]);
      psz += strlen(aStrings[i]) + 1;
    }
    NedUtilStrArrayPrint(asz);
  }

  @param  numElem     number of string pointers that can be set by the higher layer
  @param  sizeOf      total size of text, including '\0', that will be filled in
  @return pointer to a NULL terminated array of strings
*///-----------------------------------------------------------------------------------------------
char **NedUtilStrArrayMalloc(size_t numElem, size_t sizeOf)
{
  char    **asz         = NULL;
  char     *psz;
  size_t    i;
  size_t    sizePtrs;

  sizePtrs = sizeof(char *) * (numElem + 1);
  asz      = malloc(sizePtrs + sizeOf);

  // if allocated OK, then initialize all strings to point to an empty string
  if(asz)
  {
    memset(asz, 0, sizePtrs + sizeOf);
    psz = ((char *)asz) + sizePtrs;
    for(i = 0; i < numElem; ++i)
    {
      asz[i] = psz;
    }
    asz[i] = NULL;
  }

  return asz;
}

/*!------------------------------------------------------------------------------------------------
  Get the text of the 1st element, aka asz[0]). If NedUtilStrArrayMalloc() was used, this is the
  area where to start filling in strings. Do not exceed sizeOf.

  @param  asz     a valid, NULL terminated array of strings
  @return ptr to text of 1st item. 
*///-----------------------------------------------------------------------------------------------
char *NedUtilStrArrayText(const char **asz)
{
  return (asz && *asz) ? (char *)(*asz) : NULL;
}

/*!------------------------------------------------------------------------------------------------
  Determine number of elemens in a NULL terminated string array. For example:

  const char *asz[] = { "alpha", "beta", "gamma", NULL };
  NedUtilStrArrayNumElem(asz) == 3

  @param  asz     a valid, NULL terminated array of strings
  @return number of strings in the NULL terminated string array.
*///-----------------------------------------------------------------------------------------------
size_t NedUtilStrArrayNumElem(const char **asz)
{
  size_t    numElem;

  for(numElem = 0; asz && asz[numElem]; ++numElem)
    /* just counting */;

  return numElem;
}

/*!------------------------------------------------------------------------------------------------
  Determine total sizeof(text) of all strings in a NULL terminated string array. For example:

  const char *asz[] = { "alpha", "beta", "gamma", NULL };
  NedUtilStrArraySizeOf(asz) == 17

  @param  asz     a valid, NULL terminated array of strings
  @return total text size of all strings, including '\0's
*///-----------------------------------------------------------------------------------------------
size_t NedUtilStrArraySizeOf(const char **asz)
{
  size_t    i;
  size_t    sizeOf = 0;

  for(i = 0; asz && asz[i]; ++i)
  {
    sizeOf += strlen(asz[i]) + 1;
  }

  return sizeOf;
}

/*!------------------------------------------------------------------------------------------------
  Print the NULL terminated array of strings in the form of:

  0: string1
  1: string2
  2: string3

  @param  asz     a valid, NULL terminated array of strings
  @return none
*///-----------------------------------------------------------------------------------------------
void NedUtilStrArrayPrint(const char **asz)
{
  size_t    i;

  for(i = 0; asz && asz[i]; ++i)
    printf("%zu: %s\n", i, asz[i]);
}
