/**************************************************************************/
/* compile_prefetch_hints.cpp                                             */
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
 * @file compile_prefetch_hints.cpp
 * @brief Checks that a hint can be put into a property list and names its cache.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/prefetch_hints.hpp>

#include <type_traits>

#include <SushiSYCL/property_lists/properties.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

using List = decltype(experimental::properties{experimental::prefetch_hint_L1});

static_assert(List::has_property<experimental::prefetch_hint_key>());
static_assert(List::get_property<experimental::prefetch_hint_key>() ==
              experimental::prefetch_hint_L1);
static_assert(experimental::prefetch_hint_L1 != experimental::prefetch_hint_L2);
static_assert(experimental::prefetch_hint_L3 != experimental::prefetch_hint_L4);
static_assert(
    std::is_same_v<decltype(experimental::prefetch_hint_L2),
                   decltype(experimental::prefetch_hint<experimental::cache_level::L2, void>)>);
