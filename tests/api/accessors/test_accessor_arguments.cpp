/**************************************************************************/
/* test_accessor_arguments.cpp                                            */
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
 * @file test_accessor_arguments.cpp
 * @brief Tests which elements an accessor may reach and what it needs of them.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/accessor_arguments.hpp>

#include <gtest/gtest.h>

#include <cstddef>

using SushiSYCL::Api::discards_data;
using SushiSYCL::Api::is_access_allowed_v;
using sycl::access_mode;

static_assert(is_access_allowed_v<int, access_mode::read_write>);
static_assert(is_access_allowed_v<const int, access_mode::read>);
static_assert(!is_access_allowed_v<const int, access_mode::write>);

namespace
{
    /// @brief Returns whether an accessor with the mode @p Mode refuses those elements of 10.
    template <access_mode Mode>
    bool refuses(std::size_t shape, std::size_t offset, const sycl::property_list& properties = {})
    {
        try
        {
            static_cast<void>(discards_data<Mode>(sycl::range<1>(10), sycl::range<1>(shape),
                                                  sycl::id<1>(offset), properties));
            return false;
        }
        catch (const sycl::exception& error)
        {
            return error.code() == sycl::errc::invalid;
        }
    }
} // namespace

TEST(Small_AccessorArguments, StayInsideTheBuffer)
{
    EXPECT_FALSE(refuses<access_mode::read>(4, 6));
    EXPECT_TRUE(refuses<access_mode::read>(5, 6));
    EXPECT_TRUE(refuses<access_mode::read>(0, 11));
    EXPECT_TRUE(refuses<access_mode::read>(~std::size_t{0}, 1));
}

TEST(Small_AccessorArguments, LetOnlyAWriterLeaveTheDataOut)
{
    EXPECT_FALSE(refuses<access_mode::write>(10, 0, sycl::no_init));
    EXPECT_FALSE(refuses<access_mode::read_write>(10, 0, sycl::no_init));
    EXPECT_TRUE(refuses<access_mode::read>(10, 0, sycl::no_init));
}

TEST(Small_AccessorArguments, KeepTheDataAroundABlock)
{
    const sycl::range<2> extent(4, 5);
    EXPECT_TRUE(discards_data<access_mode::write>(extent, extent, sycl::id<2>(), sycl::no_init));
    EXPECT_FALSE(discards_data<access_mode::write>(extent, sycl::range<2>(4, 4), sycl::id<2>(),
                                                   sycl::no_init));
    EXPECT_FALSE(discards_data<access_mode::write>(extent, extent, sycl::id<2>(), {}));
}
