/**************************************************************************/
/* test_groups.cpp                                                        */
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
 * @file test_groups.cpp
 * @brief Tests kernels with work-groups on a queue.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/atomics/atomic_ref.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/group_algorithms/group_barrier.hpp>
#include <SushiSYCL/group_algorithms/group_reductions.hpp>

#include "language_mode.hpp"
#include "shared_vector.hpp"

/// @brief Names a kernel.
class NamedQueueGroups;

namespace
{
    /// @brief Asks for sub-groups of @p Size work-items and does nothing.
    template <std::uint32_t Size>
    struct NeedsSubGroupsOf
    {
            void operator()(sycl::nd_item<1>) const
            {
            }
    };

    /// @brief Asks that its sub-groups go on whatever the others do, and does nothing.
    struct NeedsSubGroupProgress
    {
            void operator()(sycl::nd_item<1>) const
            {
            }
    };

    /// @brief Waits until as many work-groups have come as the launch has.
    struct MeetsOtherGroups
    {
            int* arrived; /**< Counts the groups that came. */

            void operator()(sycl::nd_item<1> item) const
            {
                const auto count = [this]
                {
                    return sycl::atomic_ref<int, sycl::memory_order::acq_rel,
                                            sycl::memory_scope::device>(*arrived);
                };
                count().fetch_add(1);
                while (count().load() < static_cast<int>(item.get_group_range(0)))
                {
                }
            }
    };

    /// @brief Asks for groups that run at once, though a range has none, and does nothing.
    struct RunsTogetherWithoutGroups
    {
            void operator()(sycl::id<1>) const
            {
            }
    };

    /// @brief Returns the code of the exception a launch of @p kernel over @p range throws.
    template <typename Kernel>
    std::error_code refusal_of(const sycl::nd_range<1>& range, const Kernel& kernel)
    {
        sycl::queue queue;
        try
        {
            queue.parallel_for(range, kernel).wait();
        }
        catch (const sycl::exception& error)
        {
            return error.code();
        }
        return {};
    }

    /// @brief Returns the code of the exception a launch of groups of @p local in @p global throws.
    std::error_code refusal_of(sycl::range<2> global, sycl::range<2> local)
    {
        sycl::queue queue;
        try
        {
            queue
                .parallel_for(sycl::nd_range<2>(global, local),
                              [](sycl::nd_item<2>)
                              {
                              })
                .wait();
        }
        catch (const sycl::exception& error)
        {
            return error.code();
        }
        return {};
    }
} // namespace

/// @brief Says what the kernels above ask for.
template <std::uint32_t Size>
struct SushiSYCL::KernelNeeds<NeedsSubGroupsOf<Size>>
{
        static constexpr GroupNeeds K_GROUPS{};
        static constexpr DeviceNeeds K_DEVICE{Size, nullptr, 0};
};

/// @brief Says what `NeedsSubGroupProgress` asks for.
template <>
struct SushiSYCL::KernelNeeds<NeedsSubGroupProgress>
{
        static constexpr GroupNeeds K_GROUPS{};
        static constexpr DeviceNeeds K_DEVICE{0, nullptr, 0, {0, 2, 0}};
};

/// @brief Says that the groups of `MeetsOtherGroups` wait for each other.
template <>
struct SushiSYCL::KernelNeeds<MeetsOtherGroups>
{
        static constexpr GroupNeeds K_GROUPS{0, {{0, 0, 0}}, {{0, 0, 0}}, 0, true};
        static constexpr DeviceNeeds K_DEVICE{};
};

/// @brief Says what `RunsTogetherWithoutGroups` asks for.
template <>
struct SushiSYCL::KernelNeeds<RunsTogetherWithoutGroups> : SushiSYCL::KernelNeeds<MeetsOtherGroups>
{
};

TEST(Medium_QueueGroups, SY_IN_MODE(RunEachWorkItemOnceWithItsPlace))
{
    sycl::queue queue;
    SharedVector<std::size_t> places = shared_vector<std::size_t>(queue, 6 * 8 * 10, 0);
    queue
        .parallel_for<NamedQueueGroups>(sycl::nd_range<3>({6, 8, 10}, {3, 2, 5}),
                                        [place = places.data()](sycl::nd_item<3> item)
                                        {
                                            place[item.get_global_linear_id()] +=
                                                item.get_global_id(0) * 80 +
                                                item.get_global_id(1) * 10 + item.get_global_id(2) +
                                                1;
                                        })
        .wait();
    for (std::size_t index = 0; index < places.size(); ++index)
    {
        ASSERT_EQ(places[index], index + 1);
    }
}

TEST(Medium_QueueGroups, SY_IN_MODE(WaitForEachOtherAndReduce))
{
    constexpr std::size_t K_SIZE = 64;
    sycl::queue queue;
    SharedVector<int> numbers = shared_vector(queue, K_SIZE * 100, 0);
    SharedVector<int> sums = shared_vector(queue, numbers.size(), 0);
    const sycl::event filled = queue.fill(numbers.data(), 1, numbers.size());
    queue
        .parallel_for(sycl::nd_range<1>(numbers.size(), K_SIZE), filled,
                      [number = numbers.data(), sum = sums.data()](sycl::nd_item<1> item)
                      {
                          const std::size_t own = item.get_global_id(0);
                          number[own] += static_cast<int>(item.get_local_id(0));
                          sycl::group_barrier(item.get_group());
                          const std::size_t first = own - item.get_local_id(0);
                          const std::size_t opposite = first + K_SIZE - 1 - item.get_local_id(0);
                          sum[own] = sycl::reduce_over_group(item.get_group(), number[opposite],
                                                             sycl::plus<>());
                      })
        .wait();
    EXPECT_EQ(on_host(sums), std::vector<int>(sums.size(), 64 + 63 * 32));
}

TEST(Medium_QueueGroups, SY_IN_MODE(AreRefusedWhenTheyDoNotFit))
{
    EXPECT_EQ(refusal_of({8, 9}, {2, 4}), sycl::errc::nd_range);
    EXPECT_EQ(refusal_of({8, 8}, {2, 0}), sycl::errc::nd_range);
    EXPECT_EQ(refusal_of({1, 1 << 20}, {1, 1 << 20}), sycl::errc::nd_range);
    EXPECT_EQ(refusal_of({8, 8}, {2, 4}), std::error_code());
}

TEST(Medium_QueueGroups, SY_IN_MODE(RunNothingOverAnEmptyRange))
{
    sycl::queue queue;
    SharedVector<int> runs = shared_vector(queue, 1, 0);
    queue
        .parallel_for(sycl::nd_range<1>(0, 4),
                      [run = runs.data()](sycl::nd_item<1>)
                      {
                          ++*run;
                      })
        .wait();
    EXPECT_EQ(runs[0], 0);
}

TEST(Medium_QueueGroups, SY_IN_MODE(AreRefusedWithSubGroupsTheDeviceDoesNotHave))
{
    EXPECT_EQ(refusal_of({64, 64}, NeedsSubGroupsOf<32>{}), std::error_code());
    EXPECT_EQ(refusal_of({64, 64}, NeedsSubGroupsOf<7>{}), sycl::errc::kernel_not_supported);
}

TEST(Medium_QueueGroups, SY_IN_MODE(AreRefusedWithMoreProgressThanTheDevicePromises))
{
    EXPECT_EQ(refusal_of({64, 64}, NeedsSubGroupProgress{}), sycl::errc::feature_not_supported);
}

TEST(Medium_QueueGroups, SY_IN_MODE(RunAtOnceWhenTheirKernelWaitsForAllOfThem))
{
    sycl::queue queue;
    const std::size_t groups = queue.get_device().get_info<sycl::info::device::max_compute_units>();
    SharedVector<int> arrived = shared_vector(queue, 1, 0);
    queue.parallel_for(sycl::nd_range<1>(groups, 1), MeetsOtherGroups{arrived.data()}).wait();
    EXPECT_EQ(arrived[0], static_cast<int>(groups));
}

TEST(Medium_QueueGroups, SY_IN_MODE(AreRefusedWhenMoreWaitForEachOtherThanRunAtOnce))
{
    // No device runs a million work-groups at once.
    EXPECT_EQ(refusal_of(sycl::nd_range<1>(1 << 20, 1), MeetsOtherGroups{nullptr}),
              sycl::errc::nd_range);
}

TEST(Medium_QueueGroups, SY_IN_MODE(ThatWaitForEachOtherNeedASize))
{
    sycl::queue queue;
    EXPECT_THROW(queue.parallel_for(sycl::range<1>(4), RunsTogetherWithoutGroups{}),
                 sycl::exception);
}
