/**************************************************************************/
/* vulkan_commands.cpp                                                    */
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
 * @file vulkan_commands.cpp
 * @brief Records fills and copies and orders them by semaphores.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "vulkan_commands.hpp"

#include <cstdint>
#include <utility>

namespace VulkanInterop
{
    namespace
    {
        constexpr std::uint32_t K_TRANSFERS =
            Vulkan::K_ACCESS_TRANSFER_READ | Vulkan::K_ACCESS_TRANSFER_WRITE;
    } // namespace

    VulkanCommands::VulkanCommands(const VulkanDevice& device) : device_(device)
    {
        Vulkan::CommandPoolRequest request;
        request.family = device.family();
        call(device.functions().create_command_pool, device.handle(), &request, nullptr, &pool_);
    }

    VulkanCommands::~VulkanCommands()
    {
        // The result says nothing a destructor could pass on.
        static_cast<void>(device_.functions().wait_for_device(device_.handle()));
        device_.functions().destroy_command_pool(device_.handle(), pool_, nullptr);
    }

    VulkanCommands& VulkanCommands::acquire(const VulkanBuffer& buffer)
    {
        hand_over(buffer, Vulkan::K_FAMILY_EXTERNAL, device_.family());
        return *this;
    }

    VulkanCommands& VulkanCommands::release(const VulkanBuffer& buffer)
    {
        hand_over(buffer, device_.family(), Vulkan::K_FAMILY_EXTERNAL);
        return *this;
    }

    VulkanCommands& VulkanCommands::fill(const VulkanBuffer& buffer, std::uint32_t word)
    {
        order(Vulkan::K_STAGE_TRANSFER, K_TRANSFERS);
        device_.functions().record_fill(recording(), buffer.handle(), 0, buffer.bytes(), word);
        return *this;
    }

    VulkanCommands& VulkanCommands::copy(const VulkanBuffer& from, const VulkanBuffer& to,
                                         std::uint64_t offset)
    {
        order(Vulkan::K_STAGE_TRANSFER, K_TRANSFERS);
        const Vulkan::CopiedPart part{0, offset, from.bytes()};
        device_.functions().record_copy(recording(), from.handle(), to.handle(), 1, &part);
        return *this;
    }

    void VulkanCommands::submit()
    {
        start({});
    }

    void VulkanCommands::submit_between(const SemaphorePoint& before, const SemaphorePoint& after)
    {
        const Vulkan::Semaphore wait = before.semaphore.handle();
        const Vulkan::Semaphore signal = after.semaphore.handle();
        Vulkan::TimelineValues values;
        values.wait_count = 1;
        values.wait_values = &before.value;
        values.signal_count = 1;
        values.signal_values = &after.value;
        Vulkan::Submission submission;
        submission.next = &values;
        submission.wait_count = 1;
        submission.waits = &wait;
        submission.wait_stages = &Vulkan::K_STAGE_ALL_COMMANDS;
        submission.signal_count = 1;
        submission.signals = &signal;
        start(submission);
    }

    void VulkanCommands::finish() const
    {
        call(device_.functions().wait_for_queue, device_.queue());
    }

    Vulkan::CommandBuffer VulkanCommands::recording()
    {
        if (open_ == nullptr)
        {
            Vulkan::CommandBufferRequest request;
            request.pool = pool_;
            call(device_.functions().allocate_command_buffers, device_.handle(), &request, &open_);
            const Vulkan::Recording once;
            call(device_.functions().begin_recording, open_, &once);
        }
        return open_;
    }

    void VulkanCommands::order(std::uint32_t after_stage, std::uint32_t after_access)
    {
        Vulkan::MemoryBarrier barrier;
        barrier.before = Vulkan::K_ACCESS_TRANSFER_WRITE;
        barrier.after = after_access;
        device_.functions().record_barrier(recording(), Vulkan::K_STAGE_TRANSFER, after_stage, 0, 1,
                                           &barrier, 0, nullptr, 0, nullptr);
    }

    void VulkanCommands::hand_over(const VulkanBuffer& buffer, std::uint32_t from,
                                   std::uint32_t to)
    {
        const bool is_leaving = to == Vulkan::K_FAMILY_EXTERNAL;
        Vulkan::BufferBarrier barrier;
        barrier.before = is_leaving ? Vulkan::K_ACCESS_TRANSFER_WRITE : 0;
        barrier.after = is_leaving ? 0 : K_TRANSFERS;
        barrier.from_family = from;
        barrier.to_family = to;
        barrier.buffer = buffer.handle();
        device_.functions().record_barrier(recording(), Vulkan::K_STAGE_ALL_COMMANDS,
                                           Vulkan::K_STAGE_ALL_COMMANDS, 0, 0, nullptr, 1, &barrier,
                                           0, nullptr);
    }

    void VulkanCommands::start(Vulkan::Submission submission)
    {
        order(Vulkan::K_STAGE_HOST, Vulkan::K_ACCESS_HOST_READ);
        const Vulkan::CommandBuffer recorded = std::exchange(open_, nullptr);
        call(device_.functions().end_recording, recorded);
        submission.command_buffer_count = 1;
        submission.command_buffers = &recorded;
        call(device_.functions().submit, device_.queue(), 1U, &submission, std::uint64_t{0});
    }
} // namespace VulkanInterop
