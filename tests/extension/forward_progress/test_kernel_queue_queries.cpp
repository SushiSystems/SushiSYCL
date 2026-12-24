/**************************************************************************/
/* test_kernel_queue_queries.cpp                                          */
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
 * @file test_kernel_queue_queries.cpp
 * @brief Checks how many work-groups of a kernel a queue runs at once.
 * @author Mustafa Garip
 * @see tests/extension/forward_progress/README.md
 */

#include <SushiSYCL/forward_progress/kernel_queue_queries.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include <SushiSYCL/devices/device_queries.hpp>
#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/kernel_bundles/find_kernel_bundle.hpp>
#include <SushiSYCL/queues/queue.hpp>

#include "language_mode.hpp"

using sycl::ext::oneapi::experimental::info::kernel_queue_specific::max_num_work_groups;

namespace
{
    /// @brief Does nothing in a work-group.
    struct GroupedKernel
    {
            void operator()(sycl::nd_item<2>) const
            {
            }
    };

    /// @brief Holds the kernel and a queue of the host device.
    struct HostKernel
    {
            sycl::queue queue{sycl::cpu_selector_v};
            sycl::kernel kernel =
                sycl::get_kernel_bundle<GroupedKernel, sycl::bundle_state::executable>(
                    queue.get_context())
                    .get_kernel<GroupedKernel>();

            /// @brief Launches the kernel, without which the program would not have it.
            HostKernel()
            {
                queue.parallel_for(sycl::nd_range<2>({2, 2}, {1, 2}), GroupedKernel{}).wait();
            }

            /// @brief Returns how many groups like @p group run at once.
            template <typename... Group>
            [[nodiscard]] std::size_t groups_at_once(const Group&... group) const
            {
                return kernel.ext_oneapi_get_info<max_num_work_groups>(queue, group...);
            }
    };
} // namespace

TEST(Medium_KernelQueueQueries, SY_IN_MODE(CountAGroupPerThreadOfTheHost))
{
    const HostKernel on_host;
    const std::size_t threads =
        on_host.queue.get_device().get_info<sycl::info::device::max_compute_units>();
    EXPECT_EQ(on_host.groups_at_once(sycl::range<2>(1, 2)), threads);
    EXPECT_EQ(on_host.groups_at_once(sycl::range<1>(8), 256), threads);
}

TEST(Medium_KernelQueueQueries, SY_IN_MODE(CountNoGroupOfASizeTheDeviceDoesNotTake))
{
    const HostKernel on_host;
    const std::size_t most =
        on_host.queue.get_device().get_info<sycl::info::device::max_work_group_size>();
    EXPECT_EQ(on_host.groups_at_once(sycl::range<1>(most + 1)), 0U);
}

TEST(Medium_KernelQueueQueries, SY_IN_MODE(RefuseAGroupWithoutAWorkItem))
{
    const HostKernel on_host;
    try
    {
        static_cast<void>(on_host.groups_at_once(sycl::range<1>(0)));
        FAIL() << "an empty group was counted";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
