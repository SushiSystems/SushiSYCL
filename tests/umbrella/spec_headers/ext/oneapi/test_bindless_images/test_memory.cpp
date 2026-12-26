/**************************************************************************/
/* test_memory.cpp                                                        */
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
 * @file test_memory.cpp
 * @brief Tests memory of Vulkan that a queue reads and writes.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include <sycl/ext/oneapi/bindless_images.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "shared_gpu_test.hpp"
#include "shared_slot.hpp"
#include "vulkan_buffer.hpp"
#include "vulkan_commands.hpp"

using VulkanInterop::BufferMemory;
using VulkanInterop::SharedSlot;
using VulkanInterop::VulkanBuffer;
using VulkanInterop::VulkanCommands;

namespace
{
    constexpr std::uint64_t K_WORDS = 64 * 1024;
    constexpr std::uint32_t K_FROM_VULKAN = 0x56554C4B;
    constexpr std::uint32_t K_FROM_SYCL = 0x5359434C;

    /// @brief Shares memory of each kind Vulkan can export.
    class Large_VulkanMemory : public VulkanInterop::SharedGpuTest,
                               public testing::WithParamInterface<BufferMemory>
    {
    };
} // namespace

TEST_P(Large_VulkanMemory, HoldsForTheQueueWhatVulkanWrote)
{
    const SharedSlot slot(vulkan(), queue(), GetParam(), K_WORDS);
    VulkanCommands commands(vulkan());
    commands.fill(slot.buffer(), K_FROM_VULKAN).release(slot.buffer()).submit();
    commands.finish();

    std::vector<std::uint32_t> seen(K_WORDS);
    queue().memcpy(seen.data(), slot.words(), seen.size() * sizeof(std::uint32_t)).wait();
    EXPECT_EQ(seen, std::vector<std::uint32_t>(K_WORDS, K_FROM_VULKAN));
}

TEST_P(Large_VulkanMemory, HoldsForVulkanWhatTheQueueWrote)
{
    const SharedSlot slot(vulkan(), queue(), GetParam(), K_WORDS);
    const VulkanBuffer seen(vulkan(), BufferMemory::ReadByHost, K_WORDS);
    queue().fill(slot.words(), K_FROM_SYCL, K_WORDS).wait();

    VulkanCommands commands(vulkan());
    commands.acquire(slot.buffer()).copy(slot.buffer(), seen).submit();
    commands.finish();
    EXPECT_EQ(seen.read(), std::vector<std::uint32_t>(K_WORDS, K_FROM_SYCL));
}

TEST_P(Large_VulkanMemory, IsMappedFromTheOffsetAskedFor)
{
    constexpr std::uint64_t K_OFFSET = 16 * 1024;
    constexpr std::uint64_t K_PART = 1024;
    const SharedSlot slot(vulkan(), queue(), GetParam(), K_WORDS, K_OFFSET, K_PART);
    const VulkanBuffer seen(vulkan(), BufferMemory::ReadByHost, K_WORDS);
    VulkanCommands commands(vulkan());
    commands.fill(slot.buffer(), K_FROM_VULKAN).release(slot.buffer()).submit();
    commands.finish();
    queue().fill(slot.words(), K_FROM_SYCL, K_PART).wait();
    commands.acquire(slot.buffer()).copy(slot.buffer(), seen).submit();
    commands.finish();

    std::vector<std::uint32_t> expected(K_WORDS, K_FROM_VULKAN);
    std::fill_n(expected.begin() + K_OFFSET, K_PART, K_FROM_SYCL);
    EXPECT_EQ(seen.read(), expected);
}

INSTANTIATE_TEST_SUITE_P(Large_Allocations, Large_VulkanMemory,
                         testing::Values(BufferMemory::Shared, BufferMemory::SharedDedicated));
