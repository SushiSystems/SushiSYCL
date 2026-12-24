/**************************************************************************/
/* compile_span_sources.cpp                                               */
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
 * @file compile_span_sources.cpp
 * @brief Checks which objects a span shows the elements of.
 * @author Mustafa Garip
 * @see tests/api/span/README.md
 */

#include <SushiSYCL/span/span_sources.hpp>

#include <string>
#include <vector>

#include <SushiSYCL/span/span.hpp>

using namespace SushiSYCL::Api;

static_assert(is_shown_as_v<int, const int>);
static_assert(!is_shown_as_v<const int, int>);
static_assert(!is_shown_as_v<int, long>);

static_assert(is_range_of_v<std::vector<int>&, int>);
static_assert(is_range_of_v<const std::string&, const char>);
static_assert(!is_range_of_v<const std::vector<int>&, int>);
static_assert(!is_range_of_v<std::vector<int>, int>);
static_assert(is_range_of_v<std::vector<int>, const int>);
static_assert(!is_range_of_v<std::array<int, 3>&, int>);
static_assert(!is_range_of_v<sycl::span<int>&, int>);
static_assert(!is_range_of_v<int&, int>);
