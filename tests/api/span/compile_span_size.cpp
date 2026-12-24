/**************************************************************************/
/* compile_span_size.cpp                                                  */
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
 * @file compile_span_size.cpp
 * @brief Checks that a span of a fixed extent keeps no number.
 * @author Mustafa Garip
 * @see tests/api/span/README.md
 */

#include <SushiSYCL/span/span_size.hpp>

#include <type_traits>

using SushiSYCL::Api::SpanSize;

static_assert(std::is_empty_v<SpanSize<4>>);
static_assert(SpanSize<4>(4).count() == 4);
static_assert(SpanSize<sycl::dynamic_extent>(7).count() == 7);
