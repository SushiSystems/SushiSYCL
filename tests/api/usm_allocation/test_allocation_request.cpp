/**************************************************************************/
/* test_allocation_request.cpp                                            */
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
 * @file test_allocation_request.cpp
 * @brief Tests what becomes of an allocation that cannot be made.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#include <SushiSYCL/usm_allocation/allocation_request.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>

using SushiSYCL::Api::allocate;
using SushiSYCL::Api::allocate_array;
using sycl::usm::alloc;

namespace
{
    /// @brief Holds the default device and its context.
    struct Place
    {
            sycl::device device;                   /**< Is the default device. */
            sycl::context context{sycl::device()}; /**< Holds it. */
    };
} // namespace

TEST(Medium_AllocationRequest, HasNoKindForAnUnknownOne)
{
    const Place place;
    try
    {
        static_cast<void>(allocate(alloc::unknown, 0, 4, place.device, place.context));
        FAIL() << "memory of no kind was allocated";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}

TEST(Medium_AllocationRequest, IsNullForMoreMemoryThanThereIs)
{
    const Place place;
    constexpr std::size_t K_TOO_MUCH = std::numeric_limits<std::size_t>::max() / 2;
    EXPECT_EQ(allocate(alloc::device, 0, K_TOO_MUCH, place.device, place.context), nullptr);
    EXPECT_EQ(allocate_array<double>(alloc::device, 0, K_TOO_MUCH, place.device, place.context),
              nullptr);
}

TEST(Medium_AllocationRequest, IsNullForAnAlignmentThatIsNoPowerOfTwo)
{
    const Place place;
    EXPECT_EQ(allocate(alloc::device, 24, 8, place.device, place.context), nullptr);
}
