/**************************************************************************/
/* test_usm_allocator.cpp                                                 */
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
 * @file test_usm_allocator.cpp
 * @brief Tests a container whose memory a device reaches.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#include <SushiSYCL/usm_allocation/usm_allocator.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include <SushiSYCL/usm_allocation/usm_pointers.hpp>

using sycl::usm_allocator;
using sycl::usm::alloc;

TEST(Medium_UsmAllocator, GivesAContainerSharedMemory)
{
    const sycl::queue place;
    const usm_allocator<int, alloc::shared> allocator(place);
    std::vector<int, usm_allocator<int, alloc::shared>> numbers({1, 2, 3}, allocator);
    numbers.push_back(4);
    EXPECT_EQ(numbers.back(), 4);
    EXPECT_EQ(sycl::get_pointer_type(numbers.data(), place.get_context()), alloc::shared);
}

TEST(Medium_UsmAllocator, EqualsTheAllocatorsOfTheSamePlace)
{
    const sycl::queue place;
    const usm_allocator<int, alloc::host> first(place);
    const usm_allocator<int, alloc::host> second(place.get_context(), place.get_device());
    EXPECT_EQ(first, second);
    using Rebound = std::allocator_traits<usm_allocator<int, alloc::host>>::rebind_alloc<double>;
    const Rebound rebound(first);
    EXPECT_EQ((usm_allocator<int, alloc::host>(rebound)), first);
    EXPECT_NE(first, (usm_allocator<int, alloc::host>(sycl::queue())));
}
