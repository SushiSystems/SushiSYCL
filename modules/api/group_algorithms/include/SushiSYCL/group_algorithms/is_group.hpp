/**************************************************************************/
/* is_group.hpp                                                           */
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
 * @file is_group.hpp
 * @brief Declares which types are groups.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/index_space/group.hpp>
#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names the group a SYCL type stands for; `void` when it stands for none.
    template <typename Candidate>
    struct GroupKind
    {
            using Type = void;
    };

    /// @brief Is the case of a work-group.
    template <int Dimensions>
    struct GroupKind<sycl::group<Dimensions>>
    {
            using Type = WorkGroup;
    };

    /// @brief Is the case of a sub-group.
    template <>
    struct GroupKind<sycl::sub_group>
    {
            using Type = SubGroup;
    };

    /// @brief Is the group of the direct tier that the SYCL type @p Group stands for.
    template <typename Group>
    using GroupKindOf = typename GroupKind<std::decay_t<Group>>::Type;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Is true for `group` and `sub_group`.
        template <typename Candidate>
        struct is_group
            : std::bool_constant<!std::is_void_v<SushiSYCL::Api::GroupKindOf<Candidate>>>
        {
        };

        /// @brief Says whether @p Candidate is a group.
        template <typename Candidate>
        inline constexpr bool is_group_v = is_group<Candidate>::value;
    } // namespace sushisycl_v0
} // namespace sycl
