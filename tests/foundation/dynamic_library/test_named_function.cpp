/**************************************************************************/
/* test_named_function.cpp                                                */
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
 * @file test_named_function.cpp
 * @brief Tests a function that knows its name.
 * @author Mustafa Garip
 * @see tests/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/named_function.hpp>

#include <gtest/gtest.h>

using SushiSYCL::NamedFunction;

namespace
{
    /// @brief Returns twice @p number.
    int twice(int number)
    {
        return 2 * number;
    }
} // namespace

TEST(Small_NamedFunction, KeepsItsNameWhenItsFunctionIsReplaced)
{
    NamedFunction<int(int)> function(&twice, "twice");
    function = [](int number)
    {
        return number;
    };
    EXPECT_EQ(function(21), 21);
    EXPECT_STREQ(function.name(), "twice");
    function = nullptr;
    EXPECT_FALSE(function);
}
