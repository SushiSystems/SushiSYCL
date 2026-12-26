/**************************************************************************/
/* shuffled_host.hpp                                                      */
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
 * @file shuffled_host.hpp
 * @brief Declares a target of the host whose group algorithms are those of the GPUs.
 * @author Mustafa Garip
 * @see tests/device/shuffle_groups/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/shuffle_groups/shuffle_groups.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

/// @brief Gives `ShuffleGroups` the host's sub-groups, whose lanes exchange a word by a selection.
struct ShuffledHost : SushiSYCL::ShuffleGroups<ShuffledHost>
{
        using Host = SushiSYCL::TargetHost::HostTarget;

        static constexpr std::uint32_t K_MAX_SUB_GROUPS = 8;

        static std::uint32_t local_linear_id()
        {
            return Host::sub_group_id() * Host::sub_group_max_size() + Host::sub_group_local_id();
        }

        static std::uint32_t sub_group_id()
        {
            return Host::sub_group_id();
        }

        static std::uint32_t sub_group_count()
        {
            return Host::sub_group_count();
        }

        static std::uint32_t sub_group_local_id()
        {
            return Host::sub_group_local_id();
        }

        static std::uint32_t sub_group_size()
        {
            return Host::sub_group_size();
        }

        static void barrier(SushiSYCL::GroupScope scope, SushiSYCL::MemoryScope visibility)
        {
            Host::barrier(scope, visibility);
        }

        static std::uint32_t shuffle(std::uint32_t word, std::uint32_t lane)
        {
            return Host::select(SushiSYCL::GroupScope::SubGroup, word, lane);
        }

        static bool any_lane(bool value)
        {
            return Host::any(SushiSYCL::GroupScope::SubGroup, value);
        }

        template <std::size_t Size, std::size_t Alignment>
        static void* static_local()
        {
            return Host::static_local<Size, Alignment>();
        }
};
