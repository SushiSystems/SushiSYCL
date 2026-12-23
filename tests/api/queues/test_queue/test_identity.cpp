/**************************************************************************/
/* test_identity.cpp                                                      */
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
 * @file test_identity.cpp
 * @brief Tests what a queue says about itself.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <functional>

using sycl::queue;

TEST(Medium_QueueIdentity, HasTheDeviceAndTheContextItWasMadeWith)
{
    const sycl::context owner;
    const sycl::device target = owner.get_devices().front();
    const queue made(owner, target);
    EXPECT_EQ(made.get_context(), owner);
    EXPECT_EQ(made.get_info<sycl::info::queue::context>(), owner);
    EXPECT_EQ(made.get_device(), target);
    EXPECT_EQ(made.get_info<sycl::info::queue::device>(), target);
    EXPECT_EQ(made.get_backend(), target.get_backend());
    EXPECT_EQ(queue(sycl::cpu_selector_v).get_device(), sycl::device(sycl::cpu_selector_v));
}

TEST(Medium_QueueIdentity, IsInOrderOnlyWhenItIsAskedFor)
{
    using sycl::property::queue::in_order;
    EXPECT_FALSE(queue().is_in_order());
    EXPECT_THROW(static_cast<void>(queue().get_property<in_order>()), sycl::exception);
    const queue ordered{in_order{}};
    EXPECT_TRUE(ordered.is_in_order());
    EXPECT_NO_THROW(static_cast<void>(ordered.get_property<in_order>()));
}

TEST(Medium_QueueIdentity, EqualsItsCopiesAlone)
{
    const queue first;
    const queue copy = first;
    EXPECT_EQ(first, copy);
    EXPECT_EQ(std::hash<queue>()(first), std::hash<queue>()(copy));
    EXPECT_NE(first, queue());
}
