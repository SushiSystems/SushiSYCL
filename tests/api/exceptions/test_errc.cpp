/**************************************************************************/
/* test_errc.cpp                                                          */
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
 * @file test_errc.cpp
 * @brief Tests the error codes of SYCL and their category.
 * @author Mustafa Garip
 * @see tests/api/exceptions/README.md
 */

#include <SushiSYCL/exceptions/errc.hpp>

#include <gtest/gtest.h>

#include <set>
#include <string>
#include <system_error>

TEST(Small_Errc, BecomesAnErrorCodeOfTheSyclCategory)
{
    const std::error_code code = sycl::errc::invalid;
    EXPECT_EQ(code, sycl::errc::invalid);
    EXPECT_NE(code, sycl::errc::runtime);
    EXPECT_EQ(code.category(), sycl::sycl_category());
    EXPECT_STREQ(code.category().name(), "sycl");
}

TEST(Small_Errc, DescribesEachCodeDifferently)
{
    std::set<std::string> messages;
    const int last = static_cast<int>(sycl::errc::backend_mismatch);
    for (int code = 0; code <= last; ++code)
    {
        messages.insert(sycl::sycl_category().message(code));
    }
    EXPECT_EQ(messages.size(), static_cast<std::size_t>(last) + 1);
    EXPECT_FALSE(messages.contains(sycl::sycl_category().message(last + 1)));
}
