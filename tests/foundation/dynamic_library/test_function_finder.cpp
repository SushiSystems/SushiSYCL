/**************************************************************************/
/* test_function_finder.cpp                                               */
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
 * @file test_function_finder.cpp
 * @brief Tests how a table is filled with functions by their names.
 * @author Mustafa Garip
 * @see tests/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/function_finder.hpp>

#include <gtest/gtest.h>

#include <string_view>

using SushiSYCL::FunctionFinder;
using SushiSYCL::NamedFunction;

namespace
{
    /// @brief Returns twice @p number.
    int twice(int number)
    {
        return 2 * number;
    }

    /// @brief Finds `twice` alone.
    void* find_twice(const char* name)
    {
        return std::string_view(name) == "twice" ? reinterpret_cast<void*>(&twice) : nullptr;
    }
} // namespace

TEST(Small_FunctionFinder, FindsAFunctionThatKnowsItsName)
{
    NamedFunction<int(int)> function;
    FunctionFinder(find_twice).find(function, "twice");
    ASSERT_TRUE(function);
    EXPECT_EQ(function(21), 42);
    EXPECT_STREQ(function.name(), "twice");
}

TEST(Small_FunctionFinder, NamesTheFirstFunctionThatIsMissing)
{
    NamedFunction<int(int)> first;
    NamedFunction<int(int)> second;
    FunctionFinder finder(find_twice);
    finder.find(first, "thrice").find(second, "never");
    EXPECT_FALSE(first);
    EXPECT_STREQ(finder.missing(), "thrice");
}

TEST(Small_FunctionFinder, MissesNoOptionalFunction)
{
    NamedFunction<int(int)> function;
    FunctionFinder finder(find_twice);
    finder.find_optional(function, "thrice");
    EXPECT_FALSE(function);
    EXPECT_EQ(finder.missing(), nullptr);
}
