/**************************************************************************/
/* test_loaded_functions.cpp                                              */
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
 * @file test_loaded_functions.cpp
 * @brief Tests the table of functions that keeps its library loaded.
 * @author Mustafa Garip
 * @see tests/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/loaded_functions.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/dynamic_library/function_finder.hpp>

using namespace SushiSYCL;

namespace
{
    /// @brief Holds the one function of the library the tests load.
    struct Answers
    {
            NamedFunction<int()> answer; /**< Returns 42. */
    };

    /// @brief Loads the library of the tests for the function @p name.
    LoadedFunctions<Answers> load_answer(const char* name)
    {
        OpenedLibrary opened = DynamicLibrary::open(SY_LOADED_LIBRARY);
        EXPECT_TRUE(opened.library) << opened.problem;
        return load_functions<Answers>(std::move(*opened.library), "the library",
                                       [name](Answers& answers, const DynamicLibrary& library)
                                       {
                                           return FunctionFinder(
                                                      [&library](const char* wanted)
                                                      {
                                                          return library.symbol(wanted);
                                                      })
                                               .find(answers.answer, name)
                                               .missing();
                                       });
    }
} // namespace

TEST(Medium_LoadedFunctions, KeepTheLibraryLoaded)
{
    const LoadedFunctions<Answers> loaded = load_answer("sy_loadable_answer");
    ASSERT_NE(loaded.table, nullptr) << loaded.problem;
    EXPECT_EQ(loaded.table->answer(), 42);
}

TEST(Medium_LoadedFunctions, NameTheFunctionTheLibraryLacks)
{
    const LoadedFunctions<Answers> loaded = load_answer("sy_missing");
    EXPECT_EQ(loaded.table, nullptr);
    EXPECT_EQ(loaded.problem, "the library has no function sy_missing");
}
