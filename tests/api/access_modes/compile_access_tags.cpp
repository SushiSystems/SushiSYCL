/**************************************************************************/
/* compile_access_tags.cpp                                                */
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
 * @file compile_access_tags.cpp
 * @brief Checks at compile time which mode and target each tag stands for.
 * @author Mustafa Garip
 * @see tests/api/access_modes/README.md
 */

#include <SushiSYCL/access_modes/access_tags.hpp>

#include <type_traits>

using SushiSYCL::Api::is_access_tag_v;
using sycl::access_mode;
using sycl::target;

/// @brief Says whether @p tag stands for @p mode and @p use.
template <typename Tag>
constexpr bool stands_for(Tag /*tag*/, access_mode mode, target use)
{
    return is_access_tag_v<Tag> && Tag::K_MODE == mode && Tag::K_TARGET == use;
}

static_assert(stands_for(sycl::read_only, access_mode::read, target::device));
static_assert(stands_for(sycl::write_only, access_mode::write, target::device));
static_assert(stands_for(sycl::read_write, access_mode::read_write, target::device));
static_assert(stands_for(sycl::read_only_host_task, access_mode::read, target::host_task));
static_assert(stands_for(sycl::write_only_host_task, access_mode::write, target::host_task));
static_assert(stands_for(sycl::read_write_host_task, access_mode::read_write, target::host_task));
static_assert(!is_access_tag_v<int>);
