/**************************************************************************/
/* test_exception_list.cpp                                                */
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
 * @file test_exception_list.cpp
 * @brief Tests that a list hands out the exceptions it was made of.
 * @author Mustafa Garip
 * @see tests/api/exceptions/README.md
 */

#include <SushiSYCL/exceptions/exception_list.hpp>

#include <gtest/gtest.h>

#include <exception>
#include <vector>

TEST(Small_ExceptionList, HandsItsExceptionsOutInOrder)
{
    const std::vector<std::exception_ptr> given{std::make_exception_ptr(1),
                                                std::make_exception_ptr(2)};
    const sycl::exception_list list(given);
    EXPECT_EQ(list.size(), 2U);
    EXPECT_EQ(std::vector<std::exception_ptr>(list.begin(), list.end()), given);
}
