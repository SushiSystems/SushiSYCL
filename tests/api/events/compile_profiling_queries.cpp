/**************************************************************************/
/* compile_profiling_queries.cpp                                          */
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
 * @file compile_profiling_queries.cpp
 * @brief Checks which time each question about a command returns.
 * @author Mustafa Garip
 * @see tests/api/events/README.md
 */

#include <SushiSYCL/events/profiling_queries.hpp>

#include <cstdint>
#include <type_traits>

namespace profiling = sycl::info::event_profiling;

inline constexpr SushiSYCL::Api::CommandPeriod K_PERIOD{1, 2, 3};

static_assert(std::is_same_v<profiling::command_submit::return_type, std::uint64_t>);
static_assert(std::is_same_v<profiling::command_start::return_type, std::uint64_t>);
static_assert(std::is_same_v<profiling::command_end::return_type, std::uint64_t>);
static_assert(profiling::command_submit::read(K_PERIOD) == 1);
static_assert(profiling::command_start::read(K_PERIOD) == 2);
static_assert(profiling::command_end::read(K_PERIOD) == 3);
