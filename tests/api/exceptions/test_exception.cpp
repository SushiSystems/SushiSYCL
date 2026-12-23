/**************************************************************************/
/* test_exception.cpp                                                     */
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
 * @file test_exception.cpp
 * @brief Tests what an exception of SYCL says about the error.
 * @author Mustafa Garip
 * @see tests/api/exceptions/README.md
 */

#include <SushiSYCL/exceptions/exception.hpp>

#include <gtest/gtest.h>

#include <system_error>
#include <type_traits>

static_assert(std::is_nothrow_copy_constructible_v<sycl::exception>);
static_assert(std::is_base_of_v<std::exception, sycl::exception>);

TEST(Small_Exception, HoldsItsCodeAndItsMessage)
{
    const sycl::exception error(sycl::make_error_code(sycl::errc::nd_range), "a bad size");
    EXPECT_EQ(error.code(), sycl::errc::nd_range);
    EXPECT_EQ(error.category(), sycl::sycl_category());
    EXPECT_STREQ(error.what(), "a bad size");
    EXPECT_FALSE(error.has_context());
}

TEST(Small_Exception, TakesTheMessageOfItsCodeWithoutOneOfItsOwn)
{
    const std::error_code code = sycl::errc::kernel;
    EXPECT_EQ(sycl::exception(code).what(), code.message());
}

TEST(Small_Exception, TakesACodeOfAnotherCategory)
{
    const sycl::exception error(7, std::generic_category(), "seven");
    EXPECT_EQ(error.code(), std::error_code(7, std::generic_category()));
    EXPECT_STREQ(error.what(), "seven");
}
