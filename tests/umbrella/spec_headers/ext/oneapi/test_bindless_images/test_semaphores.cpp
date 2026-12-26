/**************************************************************************/
/* test_semaphores.cpp                                                    */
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
 * @file test_semaphores.cpp
 * @brief Tests semaphores of Vulkan that order a queue's work with Vulkan's.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include <sycl/ext/oneapi/bindless_images.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared_gpu_test.hpp"
#include "shared_signal.hpp"
#include "shared_slot.hpp"
#include "vulkan_buffer.hpp"
#include "vulkan_commands.hpp"
#include "vulkan_semaphore.hpp"

using VulkanInterop::BufferMemory;
using VulkanInterop::SemaphoreType;
using VulkanInterop::SharedSignal;
using VulkanInterop::SharedSlot;
using VulkanInterop::VulkanBuffer;
using VulkanInterop::VulkanCommands;

namespace
{
    /// @brief Shares semaphores with Vulkan.
    using Large_VulkanSemaphores = VulkanInterop::SharedGpuTest;

    /// @brief Returns @p steps runs of @p words equal words: @p first, then 2 more in each run.
    std::vector<std::uint32_t> every_second_word(std::uint32_t first, std::size_t steps,
                                                 std::size_t words)
    {
        std::vector<std::uint32_t> expected;
        expected.reserve(steps * words);
        for (std::size_t step = 0; step < steps; ++step)
        {
            expected.insert(expected.end(), words,
                            first + 2 * static_cast<std::uint32_t>(step));
        }
        return expected;
    }
} // namespace

TEST_F(Large_VulkanSemaphores, SignalReachesVulkanWithoutALaterCall)
{
    const SharedSignal signal(vulkan(), queue(), SemaphoreType::Timeline);
    queue().ext_oneapi_signal_external_semaphore(signal.imported(), 1);
    EXPECT_TRUE(signal.vulkan().reaches(1, std::chrono::seconds(5)));
}

TEST_F(Large_VulkanSemaphores, HandASlotOverAThousandTimesWithoutTheHost)
{
    constexpr std::size_t K_STEPS = 1000;
    constexpr std::size_t K_WORDS = 256;
    const SharedSlot slot(vulkan(), queue(), BufferMemory::Shared, K_WORDS);
    const SharedSignal turn(vulkan(), queue(), SemaphoreType::Timeline);
    const VulkanBuffer seen_by_vulkan(vulkan(), BufferMemory::ReadByHost, K_STEPS * K_WORDS);
    std::uint32_t* const seen_by_sycl =
        sycl::malloc_host<std::uint32_t>(K_STEPS * K_WORDS, queue());
    VulkanCommands commands(vulkan());

    // The word of a turn is the value that ends it: odd for the queue, even for Vulkan.
    for (std::size_t step = 0; step < K_STEPS; ++step)
    {
        const std::uint32_t mine = 2 * static_cast<std::uint32_t>(step) + 1;
        queue().fill(slot.words(), mine, K_WORDS);
        queue().ext_oneapi_signal_external_semaphore(turn.imported(), mine);
        commands.acquire(slot.buffer())
            .copy(slot.buffer(), seen_by_vulkan, step * slot.buffer().bytes())
            .fill(slot.buffer(), mine + 1)
            .release(slot.buffer())
            .submit_between({turn.vulkan(), mine}, {turn.vulkan(), mine + 1});
        queue().ext_oneapi_wait_external_semaphore(turn.imported(), mine + 1);
        queue().memcpy(seen_by_sycl + step * K_WORDS, slot.words(),
                       K_WORDS * sizeof(std::uint32_t));
    }
    queue().wait_and_throw();
    commands.finish();

    EXPECT_EQ(seen_by_vulkan.read(), every_second_word(1, K_STEPS, K_WORDS));
    EXPECT_EQ(std::vector<std::uint32_t>(seen_by_sycl, seen_by_sycl + K_STEPS * K_WORDS),
              every_second_word(2, K_STEPS, K_WORDS));
    sycl::free(seen_by_sycl, queue());
}

TEST_F(Large_VulkanSemaphores, OrderOneTurnWithoutCounting)
{
    constexpr std::size_t K_WORDS = 64 * 1024;
    const SharedSlot slot(vulkan(), queue(), BufferMemory::Shared, K_WORDS);
    const SharedSignal to_vulkan(vulkan(), queue(), SemaphoreType::Binary);
    const SharedSignal to_sycl(vulkan(), queue(), SemaphoreType::Binary);
    const VulkanBuffer seen_by_vulkan(vulkan(), BufferMemory::ReadByHost, K_WORDS);
    std::vector<std::uint32_t> seen_by_sycl(K_WORDS);
    VulkanCommands commands(vulkan());

    queue().fill(slot.words(), std::uint32_t{1}, K_WORDS);
    queue().ext_oneapi_signal_external_semaphore(to_vulkan.imported());
    commands.acquire(slot.buffer())
        .copy(slot.buffer(), seen_by_vulkan)
        .fill(slot.buffer(), 2)
        .release(slot.buffer())
        .submit_between({to_vulkan.vulkan(), 0}, {to_sycl.vulkan(), 0});
    queue().ext_oneapi_wait_external_semaphore(to_sycl.imported());
    queue().memcpy(seen_by_sycl.data(), slot.words(), K_WORDS * sizeof(std::uint32_t)).wait();
    commands.finish();

    EXPECT_EQ(seen_by_vulkan.read(), std::vector<std::uint32_t>(K_WORDS, 1));
    EXPECT_EQ(seen_by_sycl, std::vector<std::uint32_t>(K_WORDS, 2));
}
