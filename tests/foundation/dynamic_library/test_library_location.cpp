/**************************************************************************/
/* test_library_location.cpp                                              */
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
 * @file test_library_location.cpp
 * @brief Tests how shared libraries are named, found by address and kept loaded.
 * @author Mustafa Garip
 * @see tests/foundation/dynamic_library/README.md
 */

#include <SushiSYCL/dynamic_library/library_location.hpp>

#include <gtest/gtest.h>

#include <filesystem>

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

using SushiSYCL::DynamicLibrary;
using SushiSYCL::OpenedLibrary;

namespace
{
    /// @brief Loads @p file, lets @p use see an address inside it, and unloads it again.
    /// @return The address, which may point nowhere by then.
    template <typename Use>
    const void* address_in(const std::filesystem::path& file, Use&& use)
    {
        const OpenedLibrary opened = DynamicLibrary::open(file);
        EXPECT_TRUE(opened.library) << opened.problem;
        const void* const address = opened.library->symbol("sy_loadable_answer");
        use(address);
        return address;
    }
} // namespace

TEST(Medium_LibraryLocation, NamesAFileAsTheBuildNamesIt)
{
    EXPECT_EQ(
        std::filesystem::path(SushiSYCL::library_file_name("sushisycl_backend_host")).extension(),
        std::filesystem::path(SY_LOADED_LIBRARY).extension());
}

TEST(Medium_LibraryLocation, FindsTheLibraryThatHoldsAnAddress)
{
    address_in(SY_LOADED_LIBRARY,
               [](const void* address)
               {
                   EXPECT_TRUE(std::filesystem::equivalent(SushiSYCL::library_holding(address),
                                                           SY_LOADED_LIBRARY));
               });
}

TEST(Medium_LibraryLocation, FindsNoLibraryForAnAddressOnTheStack)
{
    const int local = 0;
    EXPECT_TRUE(SushiSYCL::library_holding(&local).empty());
}

TEST(Medium_LibraryLocation, FindsNoLibraryOnceItsLastReferenceIsGone)
{
    const void* const address = address_in(SY_LOADED_LIBRARY,
                                           [](const void*)
                                           {
                                           });
    EXPECT_TRUE(SushiSYCL::library_holding(address).empty());
}

TEST(Medium_LibraryLocation, FindsAPinnedLibraryAfterItsLastReferenceIsGone)
{
    const void* const address = address_in(SY_PINNED_LIBRARY,
                                           [](const void* inside)
                                           {
                                               EXPECT_TRUE(SushiSYCL::pin_library_holding(inside));
                                           });
    EXPECT_TRUE(
        std::filesystem::equivalent(SushiSYCL::library_holding(address), SY_PINNED_LIBRARY));
}
