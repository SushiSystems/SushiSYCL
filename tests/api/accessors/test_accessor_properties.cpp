/**************************************************************************/
/* test_accessor_properties.cpp                                           */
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
 * @file test_accessor_properties.cpp
 * @brief Tests which properties AccessorProperties remembers and what it refuses.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/accessor_properties.hpp>

#include <gtest/gtest.h>

using SushiSYCL::Api::AccessorProperties;
using sycl::property::no_init;

TEST(Small_AccessorProperties, HasNoInitWhenItsListHasIt)
{
    const AccessorProperties properties(sycl::property_list{no_init()});
    EXPECT_TRUE(properties.has<no_init>());
    EXPECT_NO_THROW(static_cast<void>(properties.get<no_init>()));
}

TEST(Small_AccessorProperties, RefusesAPropertyItLacks)
{
    struct Other
    {
    };
    const AccessorProperties none;
    EXPECT_FALSE(none.has<no_init>());
    EXPECT_FALSE(none.has<Other>());
    EXPECT_THROW(static_cast<void>(none.get<no_init>()), sycl::exception);
    EXPECT_THROW(static_cast<void>(none.get<Other>()), sycl::exception);
}
