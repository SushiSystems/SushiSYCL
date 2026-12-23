/**************************************************************************/
/* launch_reductions.hpp                                                  */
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
 * @file launch_reductions.hpp
 * @brief Declares how a kernel with reductions is launched.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/commands/range_division.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/item_shapes/nd_item_shape.hpp>
#include <SushiSYCL/launch_options/kernel_scratch.hpp>
#include <SushiSYCL/launch_shapes/place_shape.hpp>
#include <SushiSYCL/reduction/group_total.hpp>
#include <SushiSYCL/reduction/reduction_kernels.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns a range of one item.
    template <int Dimensions>
    [[nodiscard]] constexpr sycl::range<Dimensions>
    single_item(sycl::range<Dimensions> extent) noexcept
    {
        for (int dimension = 0; dimension < Dimensions; ++dimension)
        {
            extent[dimension] = 1;
        }
        return extent;
    }

    /**
     * @brief Runs @p kernel for each place of @p extent and finishes @p terms, also over no place.
     *
     * @tparam Name The kernel's name, or `void`.
     * @tparam Commands A type with `range_division()` and `run_kernel<Name>(shape, kernel, ...)`.
     * @param options The options of the launch beside the memory the reductions need.
     */
    template <typename Name, typename Commands, int Dimensions, typename Kernel, typename Terms,
              typename... Options>
    void launch_reductions(Commands& commands, const sycl::range<Dimensions>& extent,
                           const Kernel& kernel, const Terms& terms, const Options&... options)
    {
        using Reduction = RangeReduction<Dimensions, Kernel, Terms>;
        const RangeDivision division = commands.range_division();
        const std::uint64_t groups = division.groups_for(extent.size());
        const PlaceShape shape(WorkSize{{1, 1, groups * division.group_size}},
                               WorkSize{{1, 1, division.group_size}});
        const GroupTotal<Terms> total(terms, groups);
        commands.template run_kernel<Name>(
            shape, Reduction(extent, kernel, total),
            KernelScratch<PlaceShape, Reduction>{total.scratch_size()}, options...);
    }

    /**
     * @brief Runs @p kernel in each work-item of @p extent and finishes @p terms.
     *
     * An empty range still finishes them, and the options are those above.
     */
    template <typename Name, typename Commands, int Dimensions, typename Kernel, typename Terms,
              typename... Options>
    void launch_reductions(Commands& commands, const sycl::nd_range<Dimensions>& extent,
                           const Kernel& kernel, const Terms& terms, const Options&... options)
    {
        using Shape = NdItemShape<Dimensions>;
        using Reduction = NdRangeReduction<Dimensions, Kernel, Terms>;
        const sycl::range<Dimensions> local = extent.get_local_range();
        // A group without a work-item is left for the launch to refuse.
        const bool has_groups = local.size() != 0;
        const bool is_empty = has_groups && extent.get_global_range().size() == 0;
        const std::uint64_t groups = has_groups && !is_empty ? extent.get_group_range().size() : 1;
        const Shape shape(
            is_empty ? sycl::nd_range<Dimensions>(single_item(local), single_item(local)) : extent);
        const GroupTotal<Terms> total(terms, groups);
        commands.template run_kernel<Name>(shape, Reduction(is_empty, kernel, total),
                                           KernelScratch<Shape, Reduction>{total.scratch_size()},
                                           options...);
    }
} // namespace SushiSYCL::Api
