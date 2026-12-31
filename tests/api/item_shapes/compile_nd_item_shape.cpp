/**************************************************************************/
/* compile_nd_item_shape.cpp                                              */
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
 * @file compile_nd_item_shape.cpp
 * @brief Checks what the shape of a launch with work-groups gives a kernel.
 * @author Mustafa Garip
 * @see tests/api/item_shapes/README.md
 */

#include <SushiSYCL/item_shapes/nd_item_shape.hpp>

#include <cstddef>

#include <SushiSYCL/commands/is_launch_shape.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/index_space/item.hpp>

using SushiSYCL::is_launch_shape_v;
using SushiSYCL::Api::NdItemShape;

namespace NdItemShapeChecks
{
    /// @brief Takes a work-item and keeps its number in the launch.
    struct KeepGlobalLinearId
    {
            constexpr void operator()(sycl::nd_item<2> item) const
            {
                *linear = item.get_global_linear_id();
            }

            std::size_t* linear;
    };

    /// @brief Takes an item without work-groups.
    struct TakesAnItem
    {
            void operator()(sycl::item<2> item) const;
    };

    /// @brief Fixes its groups to 2 by 4 work-items and keeps the size it sees.
    struct KeepFixedSize
    {
            constexpr void operator()(sycl::nd_item<2> item) const
            {
                *size = item.get_local_range(0) * 10 + item.get_local_range(1);
            }

            std::size_t* size;
    };

    inline constexpr NdItemShape<2> K_SHAPE({{4, 10}, {2, 5}});

    /// @brief Returns whether the kernel gets the work-item at the last two of the three indices.
    constexpr bool gives_the_work_item_at_the_place()
    {
        std::size_t linear = 0;
        K_SHAPE.run_item(KeepGlobalLinearId{&linear}, {{0, 1, 1}, {0, 1, 2}});
        return linear == 37;
    }
} // namespace NdItemShapeChecks

template <>
struct SushiSYCL::KernelNeeds<NdItemShapeChecks::KeepFixedSize>
{
        static constexpr GroupNeeds K_GROUPS{2, {{1, 2, 4}}, {{0, 0, 0}}, 0};
        static constexpr DeviceNeeds K_DEVICE{};
};

namespace NdItemShapeChecks
{
    /// @brief Returns whether a kernel sees the size it fixes, which needs no read of the launch.
    constexpr bool gives_the_fixed_size()
    {
        std::size_t size = 0;
        K_SHAPE.run_item(KeepFixedSize{&size}, {{0, 0, 0}, {0, 0, 0}});
        return size == 24;
    }
} // namespace NdItemShapeChecks

using NdItemShapeChecks::K_SHAPE;

static_assert(NdItemShapeChecks::gives_the_work_item_at_the_place());
static_assert(NdItemShapeChecks::gives_the_fixed_size());
static_assert(K_SHAPE.global_size().counts[0] == 1 && K_SHAPE.global_size().counts[2] == 10);
static_assert(K_SHAPE.local_size().counts[0] == 1 && K_SHAPE.local_size().counts[1] == 2);
static_assert(K_SHAPE.group_counts().counts[0] == 1 && K_SHAPE.group_counts().counts[2] == 2);
static_assert(is_launch_shape_v<NdItemShape<2>, NdItemShapeChecks::KeepGlobalLinearId>);
static_assert(!is_launch_shape_v<NdItemShape<2>, NdItemShapeChecks::TakesAnItem>);
