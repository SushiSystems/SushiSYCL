/**************************************************************************/
/* test_property_list.cpp                                                 */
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
 * @file test_property_list.cpp
 * @brief Tests what a list of properties holds.
 * @author Mustafa Garip
 * @see tests/api/properties/README.md
 */

#include <SushiSYCL/properties/property_list.hpp>

#include <gtest/gtest.h>

#include <type_traits>

namespace
{
    /// @brief Is a property with a value.
    struct Width
    {
            int value;
    };

    /// @brief Is a property without one.
    struct Narrow
    {
    };
} // namespace

template <>
struct sycl::is_property<Width> : std::true_type
{
};

template <>
struct sycl::is_property<Narrow> : std::true_type
{
};

static_assert(std::is_constructible_v<sycl::property_list, Width, Narrow>);
static_assert(!std::is_constructible_v<sycl::property_list, int>);
static_assert(!sycl::is_property_of_v<Width, int>);

TEST(Small_PropertyList, ReturnsThePropertiesItWasMadeWith)
{
    const sycl::property_list properties{Width{640}};
    EXPECT_TRUE(properties.has_property<Width>());
    EXPECT_EQ(properties.get_property<Width>().value, 640);
    EXPECT_FALSE(properties.has_property<Narrow>());
}

TEST(Small_PropertyList, IsEmptyByDefault)
{
    EXPECT_EQ(sycl::property_list{}.size(), 0U);
}
