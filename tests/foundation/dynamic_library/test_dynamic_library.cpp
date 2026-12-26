/**************************************************************************/
/* test_dynamic_library.cpp                                               */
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
 * @file test_dynamic_library.cpp
 * @brief Tests the loading of a shared library and the lookup of its symbols.
 * @author Mustafa Garip
 * @see tests/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <utility>

#include <SushiSYCL/dynamic_library/library_location.hpp>

using SushiSYCL::DynamicLibrary;
using SushiSYCL::OpenedLibrary;

TEST(Medium_DynamicLibrary, GivesTheExportedFunctionOfALoadedLibrary)
{
    const OpenedLibrary opened = DynamicLibrary::open(SY_LOADED_LIBRARY);
    ASSERT_TRUE(opened.library) << opened.problem;
    const auto answer = reinterpret_cast<int (*)()>(opened.library->symbol("sy_loadable_answer"));
    ASSERT_NE(answer, nullptr);
    EXPECT_EQ(answer(), 42);
}

TEST(Medium_DynamicLibrary, GivesNoSymbolTheLibraryLacks)
{
    const OpenedLibrary opened = DynamicLibrary::open(SY_LOADED_LIBRARY);
    ASSERT_TRUE(opened.library) << opened.problem;
    EXPECT_EQ(opened.library->symbol("sy_missing"), nullptr);
}

TEST(Medium_DynamicLibrary, SaysWhyAMissingFileIsNotLoaded)
{
    const std::filesystem::path loaded(SY_LOADED_LIBRARY);
    const OpenedLibrary opened = DynamicLibrary::open(loaded.parent_path() / "sy_no_such_library");
    EXPECT_FALSE(opened.library);
    EXPECT_FALSE(opened.problem.empty());
}

TEST(Medium_DynamicLibrary, LooksForABareNameInTheSystemFoldersOnly)
{
    const std::filesystem::path loaded(SY_LOADED_LIBRARY);
    EXPECT_FALSE(DynamicLibrary::open(loaded.filename()).library);
}

TEST(Medium_DynamicLibrary, StaysLoadedWithoutAReferenceWhenToldTo)
{
    OpenedLibrary opened = DynamicLibrary::open(SY_KEPT_LIBRARY);
    ASSERT_TRUE(opened.library) << opened.problem;
    const void* const inside = opened.library->symbol("sy_loadable_answer");
    std::move(*opened.library).keep_loaded();
    opened.library.reset();
    EXPECT_FALSE(SushiSYCL::library_holding(inside).empty());
}
