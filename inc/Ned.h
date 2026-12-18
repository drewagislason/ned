/*!************************************************************************************************
  @file Ned.h

  @brief  Ned.h should be included first in all files. Defines things common to all C programs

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
#ifndef NED_H
#define NED_H

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  #define EXTERN_C extern "C" {
  #define EXTERN_C_END }
#else
  #define EXTERN_C
  #define EXTERN_C_END
#endif

EXTERN_C

// not defined in older compilers
#ifndef __STDC_VERSION__
  #ifdef __cplusplus
    #define __STDC_VERSION__ __cplusplus
  #else
    #define __STDC_VERSION__ 198901L
  #endif
#endif

// determine platform
#define NED_WINDOWS   0
#define NED_MACOS     1
#define NED_LINUX     2
#ifdef _WIN32
  #define NED_PLATFORM    NED_WINDOWS
  #define NED_OS   "Windows"
#else
  #ifdef __APPLE__
    #define NED_PLATFORM  NED_MACOS
    #define NED_OS   "macOs"
  #else
    #define NED_PLATFORM  NED_LINUX
    #define NED_OS   "Linux"
  #endif
#endif

// common includes
#include <stdio.h>    // for printf(), etc..
#include <stdint.h>   // for uint32_t, uint8_t, etc..
#include <limits.h>   // for LONG_MAX, etc...
#include <stdlib.h>   // for malloc(), etc..
#include <string.h>   // for memcpy(), etc..
#include "FlyAnsi.h"  // also Fly.h: bool_t, TRUE, FALSE, NumElements
#include "FlyKey.h"
#include "NedCfg.h"

// A ned key is 32 bits: a Unicode code point (0x00-0x10FFFF), or a FlyKey special key. FlyKey keys
// 0x00-0x7f (ASCII) are the same. FlyKey keys 0x80-0xff (Up, Alt-A, Fn1...) would conflict with
// code points U+0080-U+00FF, so they are moved to the unused code points 0xD0080-0xD00FF.
typedef uint32_t nedKey_t;
#define NED_KEY_FLY_BASE      0xD0000U
#define NED_KEY_FLY_MIN       (NED_KEY_FLY_BASE + 0x80U)
#define NED_KEY_FLY_MAX       (NED_KEY_FLY_BASE + 0xffU)
// These are inline functions, not macros, so an argument like NedKeyMapGetKey() is evaluated once
static inline nedKey_t NedKeyFromFly(nedKey_t key)
{
  return (key >= 0x80U) ? (NED_KEY_FLY_BASE + key) : key;
}
static inline bool_t NedKeyIsFly(nedKey_t key)
{
  return (key < 0x80U) || ((key >= NED_KEY_FLY_MIN) && (key <= NED_KEY_FLY_MAX));
}
static inline flyKey_t NedKeyToFly(nedKey_t key)
{
  return NedKeyIsFly(key) ? (flyKey_t)(key & 0xffU) : FLY_KEY_NONE;
}
#define NED_KEY_FROM_FLY(key) NedKeyFromFly((nedKey_t)(key))
#define NED_KEY_IS_FLY(key)   NedKeyIsFly((nedKey_t)(key))
#define NED_KEY_TO_FLY(key)   NedKeyToFly((nedKey_t)(key))
#define NED_KEY_NONE          NED_KEY_FROM_FLY(FLY_KEY_NONE)
#include "NedErr.h"
#include "FlyAssert.h"

#define NEDVER        "Ned v2.1"
#define NEDVER_NUM    200         // used only for ned.json config file


void       NedExit(void);

EXTERN_C_END

#endif // NED_H
