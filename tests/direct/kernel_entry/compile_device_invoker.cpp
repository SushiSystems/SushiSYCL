/**************************************************************************/
/* compile_device_invoker.cpp                                             */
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
 * @file compile_device_invoker.cpp
 * @brief Checks that a device pass compiles the two forms of a launch into kernels.
 * @author Mustafa Garip
 * @see tests/direct/kernel_entry/README.md
 */

#include <SushiSYCL/kernel_entry/kernel_entry.hpp>

#include <cstdint>

#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/kernel_entry/launch_argument.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

/// @brief Names the kernel over a plain range.
class RangeKernel;

/// @brief Names the kernel with work-groups.
class GroupKernel;

/// @brief Names the kernel that fixes its sizes.
class FixedKernel;

namespace DeviceInvokerCheck
{
    /// @brief Calls a kernel with the last index of a plane.
    struct PlaneShape
    {
            SushiSYCL::WorkSize size;

            [[nodiscard]] SushiSYCL::WorkSize global_size() const
            {
                return size;
            }

            [[nodiscard]] SushiSYCL::WorkSize local_size() const
            {
                return {{0, 0, 0}};
            }

            [[nodiscard]] std::uint64_t item_count() const
            {
                return size.item_count();
            }

            [[nodiscard]] SushiSYCL::ItemIndices indices_of(std::uint64_t item) const
            {
                return {0, item / size.counts[2], item % size.counts[2]};
            }

            template <typename Kernel>
            auto run_item(const Kernel& kernel, std::uint64_t, std::uint64_t row,
                          std::uint64_t column) const -> decltype(kernel(row, column))
            {
                kernel(row, column);
            }
    };

    /// @brief Calls a kernel with the place of a work-item.
    struct GroupShape : PlaneShape
    {
            [[nodiscard]] SushiSYCL::WorkSize local_size() const
            {
                return {{1, 4, 4}};
            }

            [[nodiscard]] SushiSYCL::WorkSize group_counts() const
            {
                return {{size.counts[0], size.counts[1] / 4, size.counts[2] / 4}};
            }

            template <typename Kernel>
            auto run_item(const Kernel& kernel, const SushiSYCL::WorkItemPlace& place) const
                -> decltype(kernel(place))
            {
                kernel(place);
            }
    };

    /// @brief Writes a number that names the item.
    struct WriteItem
    {
            std::uint64_t* results;

            void operator()(std::uint64_t row, std::uint64_t column) const
            {
                results[row] = column;
            }

            void operator()(const SushiSYCL::WorkItemPlace& place) const
            {
                results[place.group[2]] = place.local[2];
            }
    };

    /// @brief Does the same with fixed sizes.
    struct WriteFixedItem : WriteItem
    {
    };
} // namespace DeviceInvokerCheck

/// @brief Fixes groups of 4 by 32 work-items and sub-groups of 32.
template <>
struct SushiSYCL::KernelNeeds<DeviceInvokerCheck::WriteFixedItem>
{
        static constexpr GroupNeeds K_GROUPS{2, {{1, 4, 32}}, {{0, 0, 0}}, 0};
        static constexpr DeviceNeeds K_DEVICE{32, nullptr, 0};
};

/// @brief Launches each kernel, which makes the front end compile them.
void launch_each(SushiSYCL::KernelEntry& entry, std::uint64_t* results)
{
    using namespace DeviceInvokerCheck;
    entry.enter<RangeKernel>(
        SushiSYCL::LaunchArgument<PlaneShape, WriteItem>{{{{1, 4, 4}}}, {results}});
    entry.enter_full_range<RangeKernel>(
        SushiSYCL::LaunchArgument<PlaneShape, WriteItem>{{{{1, 4, 4}}}, {results}});
    entry.enter<GroupKernel>(
        SushiSYCL::LaunchArgument<GroupShape, WriteItem>{{{{{1, 4, 4}}}}, {results}});
    entry.enter<FixedKernel>(
        SushiSYCL::LaunchArgument<GroupShape, WriteFixedItem>{{{{{1, 4, 32}}}}, {{results}}});
}
