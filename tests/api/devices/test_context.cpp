/**************************************************************************/
/* test_context.cpp                                                       */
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
 * @file test_context.cpp
 * @brief Tests which devices a context holds and which exceptions name it.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/context.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <vector>

using sycl::context;
using sycl::device;

TEST(Medium_Context, HoldsTheDevicesItWasMadeWith)
{
    const device target;
    const context owner(target);
    EXPECT_EQ(owner.get_devices(), std::vector<device>{target});
    EXPECT_EQ(owner.get_info<sycl::info::context::devices>(), std::vector<device>{target});
    EXPECT_EQ(owner.get_platform(), target.get_platform());
    EXPECT_EQ(owner.get_info<sycl::info::context::platform>(), target.get_platform());
    EXPECT_EQ(owner.get_backend(), target.get_backend());
    EXPECT_EQ(context(target.get_platform()).get_devices(), target.get_platform().get_devices());
}

TEST(Medium_Context, NeedsADevice)
{
    try
    {
        const context owner{std::vector<device>()};
        FAIL() << "a context without a device was made";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}

TEST(Medium_Context, EqualsItsCopiesAlone)
{
    const context first;
    const context copy = first;
    const context second;
    EXPECT_EQ(first, copy);
    EXPECT_EQ(std::hash<context>()(first), std::hash<context>()(copy));
    EXPECT_NE(first, second);
}

TEST(Medium_Context, IsKeptByAnExceptionThatNamesIt)
{
    const context owner;
    const sycl::exception with(owner, sycl::make_error_code(sycl::errc::runtime), "a failure");
    ASSERT_TRUE(with.has_context());
    EXPECT_EQ(with.get_context(), owner);
    EXPECT_STREQ(with.what(), "a failure");
    const sycl::exception without(sycl::make_error_code(sycl::errc::runtime), "a failure");
    EXPECT_THROW(static_cast<void>(without.get_context()), sycl::exception);
}
