/**************************************************************************/
/* test_use_root_sync.cpp                                                 */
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
 * @file test_use_root_sync.cpp
 * @brief Checks a kernel whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see tests/extension/forward_progress/README.md
 */

#include <SushiSYCL/forward_progress/use_root_sync.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include <SushiSYCL/atomics/atomic_ref.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/forward_progress/kernel_queue_queries.hpp>
#include <SushiSYCL/kernel_bundles/find_kernel_bundle.hpp>
#include <SushiSYCL/kernel_properties/embedded_properties.hpp>
#include <SushiSYCL/queues/queue.hpp>

#include "language_mode.hpp"
#include "shared_vector.hpp"

namespace experimental = sycl::ext::oneapi::experimental;

namespace
{
    /// @brief Passes a number from the last group to the first, each waiting for the one behind it.
    struct PassesTickets
    {
            int* ticket; /**< Is the group whose turn it is. */

            void operator()(sycl::nd_item<1> item) const
            {
                const sycl::atomic_ref<int, sycl::memory_order::acq_rel, sycl::memory_scope::device>
                    turn(*ticket);
                const int own = static_cast<int>(item.get_group(0));
                while (turn.load() != own)
                {
                }
                turn.store(own - 1);
            }

            auto get(experimental::properties_tag) const
            {
                return experimental::properties{experimental::use_root_sync};
            }
    };

    /// @brief Returns how many groups of one work-item the device of @p queue runs at once.
    std::size_t groups_at_once(const sycl::queue& queue)
    {
        using experimental::info::kernel_queue_specific::max_num_work_groups;
        return sycl::get_kernel_bundle<PassesTickets, sycl::bundle_state::executable>(
                   queue.get_context())
            .get_kernel<PassesTickets>()
            .ext_oneapi_get_info<max_num_work_groups>(queue, sycl::range<1>(1));
    }
} // namespace

TEST(Medium_UseRootSync, SY_IN_MODE(RunsEveryGroupAtOnce))
{
    sycl::queue queue;
    const std::size_t groups = groups_at_once(queue);
    SharedVector<int> ticket = shared_vector(queue, 1, static_cast<int>(groups) - 1);
    ASSERT_GT(groups, 1U);
    queue.parallel_for(sycl::nd_range<1>(groups, 1), PassesTickets{ticket.data()}).wait_and_throw();
    EXPECT_EQ(ticket[0], -1);
}

TEST(Medium_UseRootSync, SY_IN_MODE(RefusesMoreGroupsThanRunAtOnce))
{
    sycl::queue queue;
    const std::size_t groups = groups_at_once(queue);
    int ticket = 0;
    try
    {
        queue.parallel_for(sycl::nd_range<1>(groups + 1, 1), PassesTickets{&ticket});
        FAIL() << "the launch was taken";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::nd_range);
    }
}
