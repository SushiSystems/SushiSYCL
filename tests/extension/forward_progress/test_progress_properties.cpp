/**************************************************************************/
/* test_progress_properties.cpp                                           */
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
 * @file test_progress_properties.cpp
 * @brief Checks what a launch does with the properties about progress.
 * @author Mustafa Garip
 * @see tests/extension/forward_progress/README.md
 */

#include <SushiSYCL/forward_progress/progress_properties.hpp>

#include <gtest/gtest.h>

#include <system_error>

#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/kernel_properties/embedded_properties.hpp>
#include <SushiSYCL/queues/queue.hpp>

#include "language_mode.hpp"

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::execution_scope;
using experimental::forward_progress_guarantee;

namespace
{
    /// @brief Does nothing and asks for the progress of its groups by @p Guarantee.
    template <forward_progress_guarantee Guarantee>
    struct NeedsGroupProgress
    {
            void operator()(sycl::nd_item<1>) const
            {
            }

            auto get(experimental::properties_tag) const
            {
                return experimental::properties{
                    experimental::work_group_progress<Guarantee, execution_scope::root_group>};
            }
    };

    /// @brief Does nothing and asks for more progress of its work-items than a fiber has.
    struct NeedsItemProgress
    {
            void operator()(sycl::nd_item<1>) const
            {
            }

            auto get(experimental::properties_tag) const
            {
                return experimental::properties{
                    experimental::work_item_progress<forward_progress_guarantee::parallel,
                                                     execution_scope::work_group>,
                    experimental::sub_group_progress<forward_progress_guarantee::weakly_parallel,
                                                     execution_scope::work_group>};
            }
    };

    /// @brief Returns the code of the exception a launch of @p kernel on the CPU throws.
    template <typename Kernel>
    std::error_code refusal_of(const Kernel& kernel)
    {
        sycl::queue queue{sycl::cpu_selector_v};
        try
        {
            queue.parallel_for(sycl::nd_range<1>(8, 4), kernel).wait();
        }
        catch (const sycl::exception& error)
        {
            return error.code();
        }
        return {};
    }
} // namespace

TEST(Medium_ProgressProperties, SY_IN_MODE(LaunchWhereTheDeviceKeepsThePromise))
{
    EXPECT_EQ(refusal_of(NeedsGroupProgress<forward_progress_guarantee::weakly_parallel>{}),
              std::error_code());
    EXPECT_EQ(refusal_of(NeedsGroupProgress<forward_progress_guarantee::parallel>{}),
              std::error_code());
}

TEST(Medium_ProgressProperties, SY_IN_MODE(RefuseTheLaunchWhereItDoesNot))
{
    EXPECT_EQ(refusal_of(NeedsGroupProgress<forward_progress_guarantee::concurrent>{}),
              sycl::errc::feature_not_supported);
    EXPECT_EQ(refusal_of(NeedsItemProgress{}), sycl::errc::feature_not_supported);
}
