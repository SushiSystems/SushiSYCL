/**************************************************************************/
/* compile_amdgcn_target.cpp                                              */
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
 * @file compile_amdgcn_target.cpp
 * @brief Checks that a device pass for an AMD GPU compiles everything the target offers.
 * @author Mustafa Garip
 * @see tests/device/target_amdgcn/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)

#include <SushiSYCL/target_amdgcn/amdgcn_target.hpp>

#include <cstdint>

#include <SushiSYCL/target_contract/architecture_number.hpp>
#include <SushiSYCL/target_contract/has_launch_place.hpp>
#include <SushiSYCL/target_contract/is_target_intrinsics.hpp>

#include "target_uses.hpp"

using Target = SushiSYCL::TargetAmdgcn::AmdgcnTarget;

#if defined(__gfx10_3_generic__)
constexpr std::uint64_t K_STEPPING = 0;
#else
constexpr std::uint64_t K_STEPPING = 6;
#endif

static_assert(SushiSYCL::is_target_intrinsics_v<Target>);
static_assert(SushiSYCL::has_launch_place_v<Target>);
static_assert(Target::K_ARCHITECTURE == SushiSYCL::architecture_number(
                                            SushiSYCL::ArchitectureFamily::Amd, 10, 3, K_STEPPING));

/// @brief Uses the group and the place of a work-item.
__attribute__((sycl_device)) void use_places(int* results, std::uint64_t* places)
{
    results[0] = use_group<Target>(SushiSYCL::GroupScope::WorkGroup, results[0]);
    results[1] = use_group<Target>(SushiSYCL::GroupScope::SubGroup, results[1]);
    places[0] = Target::place().group[2] + Target::place().local[2] + Target::range_item();
    places[1] = Target::sub_group_count() + Target::sub_group_size() + Target::sub_group_max_size();
}

#endif
