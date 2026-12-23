/**************************************************************************/
/* test_host_memory.cpp                                                   */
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
 * @file test_host_memory.cpp
 * @brief Tests the memory a buffer allocates with the allocator of the program.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/host_memory.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <new>

#include "counting_allocator.hpp"

using SushiSYCL::Status;
using SushiSYCL::Api::HostMemory;
using SushiSYCL::Api::HostMemoryCallbacks;

namespace
{
    /// @brief Finds no memory.
    struct EmptyAllocator
    {
            using value_type = int;

            /// @brief Throws `std::bad_alloc`.
            int* allocate(std::size_t /*count*/)
            {
                throw std::bad_alloc();
            }

            /// @brief Does nothing.
            void deallocate(int* /*elements*/, std::size_t /*count*/) noexcept
            {
            }
    };
} // namespace

TEST(Small_HostMemory, AllocatesWhenItIsAskedAndFreesAtItsEnd)
{
    using Memory = HostMemory<CountingAllocator<int>>;
    AllocationCounts counts;
    const HostMemoryCallbacks callbacks =
        Memory::callbacks_of(std::make_unique<Memory>(CountingAllocator<int>(counts), 5));
    EXPECT_EQ(counts.allocated, 0U);
    void* elements = nullptr;
    EXPECT_EQ(callbacks.allocate(callbacks.data, elements), Status::Ok);
    EXPECT_NE(elements, nullptr);
    EXPECT_EQ(counts.allocated, 5U);
    callbacks.destroy(callbacks.data);
    EXPECT_EQ(counts.freed, 5U);
}

TEST(Small_HostMemory, SaysThatTheAllocatorHasFoundNothing)
{
    using Memory = HostMemory<EmptyAllocator>;
    const HostMemoryCallbacks callbacks =
        Memory::callbacks_of(std::make_unique<Memory>(EmptyAllocator(), 5));
    void* elements = nullptr;
    EXPECT_EQ(callbacks.allocate(callbacks.data, elements), Status::OutOfHostMemory);
    callbacks.destroy(callbacks.data);
}

TEST(Small_HostMemory, KeepsAnOwnerOfTheElements)
{
    const auto owner = std::make_shared<int>(1);
    const HostMemoryCallbacks callbacks = SushiSYCL::Api::kept_host_memory(owner);
    EXPECT_EQ(owner.use_count(), 2);
    callbacks.destroy(callbacks.data);
    EXPECT_EQ(owner.use_count(), 1);
}
