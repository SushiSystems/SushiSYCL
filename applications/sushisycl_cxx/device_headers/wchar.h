/**************************************************************************/
/* wchar.h                                                                */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiSYCL                               */
/*                https://github.com/SushiSystems/SushiSYCL               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file wchar.h
 * @brief Hands on `<wchar.h>` without the vector intrinsics Microsoft's own brings in.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

// Without more features than x86-64 has, the text functions in it use SSE2 alone.
#if defined(_MSC_VER) && defined(__SSE2__) && !defined(__SSE3__) && !defined(__INTRIN_H)
#include <emmintrin.h>
#include <intrin0.h>
#define __INTRIN_H
#include_next <wchar.h>
#undef __INTRIN_H
#else
#include_next <wchar.h>
#endif
