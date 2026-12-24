/**************************************************************************/
/* test_embedded_properties.cpp                                           */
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
 * @file test_embedded_properties.cpp
 * @brief Launches kernels with properties on the host device.
 * @author Mustafa Garip
 * @see tests/extension/kernel_properties/README.md
 */

#include <SushiSYCL/kernel_properties/embedded_properties.hpp>

#include <gtest/gtest.h>

#include <system_error>
#include <vector>

#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/kernel_properties/device_has.hpp>
#include <SushiSYCL/kernel_properties/sub_group_size.hpp>
#include <SushiSYCL/kernel_properties/work_group_size.hpp>
#include <SushiSYCL/queues/queue.hpp>

#include "language_mode.hpp"
#include "shared_vector.hpp"

namespace experimental = sycl::ext::oneapi::experimental;

namespace
{
    /// @brief Counts its work-items and states no property.
    struct CountItems
    {
            void operator()(sycl::nd_item<1> item) const
            {
                counts[item.get_global_id(0)] += static_cast<int>(item.get_local_range(0));
            }

            int* counts;
    };

    /// @brief States an empty list.
    struct WithoutProperties : CountItems
    {
            auto get(experimental::properties_tag) const
            {
                return experimental::properties{};
            }
    };

    /// @brief Fixes both sizes.
    struct WithSizes : CountItems
    {
            auto get(experimental::properties_tag) const
            {
                return experimental::properties{experimental::sub_group_size<32>,
                                                experimental::work_group_size<8>};
            }
    };

    /// @brief Limits its groups.
    struct WithLimit : CountItems
    {
            auto get(experimental::properties_tag) const
            {
                return experimental::properties{experimental::max_linear_work_group_size<8>};
            }
    };

    /// @brief Needs sub-groups no device has.
    struct WithOddSubGroups : CountItems
    {
            auto get(experimental::properties_tag) const
            {
                return experimental::properties{experimental::sub_group_size<7>};
            }
    };

    /// @brief Needs the aspect @p Aspect.
    template <sycl::aspect Aspect>
    struct WithAspect : CountItems
    {
            auto get(experimental::properties_tag) const
            {
                return experimental::properties{experimental::device_has<Aspect>};
            }
    };

    /// @brief Runs a @p Kernel over 16 work-items in groups of @p local.
    /// @return What the launch threw, or no error once each work-item has seen @p local.
    template <typename Kernel>
    std::error_code outcome_of(std::size_t local)
    {
        sycl::queue queue;
        SharedVector<int> counts = shared_vector(queue, 16, 0);
        try
        {
            queue.parallel_for(sycl::nd_range<1>(16, local), Kernel{{counts.data()}}).wait();
        }
        catch (const sycl::exception& error)
        {
            return error.code();
        }
        EXPECT_EQ(on_host(counts), std::vector<int>(16, static_cast<int>(local)));
        return {};
    }

    /// @brief Returns how a launch ends that needs the aspect @p needed.
    std::error_code outcome_with(sycl::aspect needed)
    {
        return sycl::queue().get_device().has(needed)
                   ? std::error_code()
                   : make_error_code(sycl::errc::kernel_not_supported);
    }
} // namespace

TEST(Medium_EmbeddedProperties, SY_IN_MODE(LetAKernelWithoutAnyRunInEveryGroup))
{
    EXPECT_EQ(outcome_of<WithoutProperties>(4), std::error_code());
    EXPECT_EQ(outcome_of<WithoutProperties>(16), std::error_code());
}

TEST(Medium_EmbeddedProperties, SY_IN_MODE(RefuseGroupsOfAnotherSize))
{
    EXPECT_EQ(outcome_of<WithSizes>(8), std::error_code());
    EXPECT_EQ(outcome_of<WithSizes>(4), sycl::errc::nd_range);
}

TEST(Medium_EmbeddedProperties, SY_IN_MODE(RefuseGroupsOverTheLimit))
{
    EXPECT_EQ(outcome_of<WithLimit>(4), std::error_code());
    EXPECT_EQ(outcome_of<WithLimit>(16), sycl::errc::nd_range);
}

TEST(Medium_EmbeddedProperties, SY_IN_MODE(RefuseADeviceWithoutWhatTheyName))
{
    EXPECT_EQ(outcome_of<WithOddSubGroups>(4), sycl::errc::kernel_not_supported);
    EXPECT_EQ(outcome_of<WithAspect<sycl::aspect::cpu>>(4), outcome_with(sycl::aspect::cpu));
    EXPECT_EQ(outcome_of<WithAspect<sycl::aspect::gpu>>(4), outcome_with(sycl::aspect::gpu));
}
