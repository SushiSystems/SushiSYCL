/**************************************************************************/
/* vulkan_functions.hpp                                                   */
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
 * @file vulkan_functions.hpp
 * @brief Declares the functions of Vulkan the sharing tests call.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

#include <SushiSYCL/dynamic_library/function_finder.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>

#include "vulkan_declarations.hpp"

namespace VulkanInterop
{
    /// @brief Holds the functions of one instance; the allocator each takes is always null.
    struct VulkanFunctions
    {
            template <typename Signature>
            using Function = SushiSYCL::NamedFunction<Signature>;

            Function<void(Vulkan::Instance, const void*)> destroy_instance; /**< Ends it. */
            Function<Vulkan::Result(Vulkan::Instance, std::uint32_t*, Vulkan::PhysicalDevice*)>
                enumerate_physical_devices; /**< Lists the GPUs. */
            Function<void(Vulkan::PhysicalDevice, Vulkan::DeviceProperties*)>
                get_properties; /**< Describes a GPU. */
            Function<void(Vulkan::PhysicalDevice, std::uint32_t*, Vulkan::QueueFamily*)>
                get_queue_families; /**< Lists its kinds of queues. */
            Function<void(Vulkan::PhysicalDevice, Vulkan::MemoryProperties*)>
                get_memory_properties; /**< Lists its kinds of memory. */

            Function<Vulkan::Result(Vulkan::PhysicalDevice, const Vulkan::DeviceRequest*,
                                    const void*, Vulkan::Device*)>
                create_device;                                          /**< Opens a GPU. */
            Function<void(Vulkan::Device, const void*)> destroy_device; /**< Closes it. */
            Function<void(Vulkan::Device, std::uint32_t, std::uint32_t, Vulkan::Queue*)>
                get_queue;                                             /**< Returns a queue. */
            Function<Vulkan::Result(Vulkan::Device)> wait_for_device;  /**< Ends all work. */
            Function<Vulkan::Result(Vulkan::Queue)> wait_for_queue;    /**< Ends its work. */
            Function<Vulkan::Result(Vulkan::Queue, std::uint32_t, const Vulkan::Submission*,
                                    std::uint64_t)>
                submit; /**< Starts work. */

            Function<Vulkan::Result(Vulkan::Device, const Vulkan::BufferRequest*, const void*,
                                    Vulkan::Buffer*)>
                create_buffer; /**< Makes a buffer without memory. */
            Function<void(Vulkan::Device, Vulkan::Buffer, const void*)>
                destroy_buffer; /**< Ends it. */
            Function<void(Vulkan::Device, Vulkan::Buffer, Vulkan::MemoryNeeds*)>
                get_memory_needs; /**< Tells what memory it takes. */
            Function<Vulkan::Result(Vulkan::Device, const Vulkan::MemoryRequest*, const void*,
                                    Vulkan::DeviceMemory*)>
                allocate_memory; /**< Allocates. */
            Function<void(Vulkan::Device, Vulkan::DeviceMemory, const void*)>
                free_memory; /**< Frees. */
            Function<Vulkan::Result(Vulkan::Device, Vulkan::Buffer, Vulkan::DeviceMemory,
                                    std::uint64_t)>
                bind_memory; /**< Puts a buffer into memory. */
            Function<Vulkan::Result(Vulkan::Device, Vulkan::DeviceMemory, std::uint64_t,
                                    std::uint64_t, std::uint32_t, void**)>
                map_memory; /**< Gives the host an address. */

            Function<Vulkan::Result(Vulkan::Device, const Vulkan::SemaphoreRequest*, const void*,
                                    Vulkan::Semaphore*)>
                create_semaphore; /**< Makes a semaphore. */
            Function<void(Vulkan::Device, Vulkan::Semaphore, const void*)>
                destroy_semaphore; /**< Ends it. */
            Function<Vulkan::Result(Vulkan::Device, const Vulkan::SemaphoreWait*, std::uint64_t)>
                wait_semaphores; /**< Lets the host wait. */

            Function<Vulkan::Result(Vulkan::Device, const Vulkan::CommandPoolRequest*, const void*,
                                    Vulkan::CommandPool*)>
                create_command_pool; /**< Makes a pool. */
            Function<void(Vulkan::Device, Vulkan::CommandPool, const void*)>
                destroy_command_pool; /**< Ends it with its buffers. */
            Function<Vulkan::Result(Vulkan::Device, const Vulkan::CommandBufferRequest*,
                                    Vulkan::CommandBuffer*)>
                allocate_command_buffers; /**< Makes command buffers. */
            Function<Vulkan::Result(Vulkan::CommandBuffer, const Vulkan::Recording*)>
                begin_recording; /**< Opens a command buffer. */
            Function<Vulkan::Result(Vulkan::CommandBuffer)> end_recording; /**< Closes it. */
            Function<void(Vulkan::CommandBuffer, Vulkan::Buffer, std::uint64_t, std::uint64_t,
                          std::uint32_t)>
                record_fill; /**< Writes one word again and again. */
            Function<void(Vulkan::CommandBuffer, Vulkan::Buffer, Vulkan::Buffer, std::uint32_t,
                          const Vulkan::CopiedPart*)>
                record_copy; /**< Copies between buffers. */
            Function<void(Vulkan::CommandBuffer, std::uint32_t, std::uint32_t, std::uint32_t,
                          std::uint32_t, const Vulkan::MemoryBarrier*, std::uint32_t,
                          const Vulkan::BufferBarrier*, std::uint32_t, const void*)>
                record_barrier; /**< Orders what stands before and after it. */

            /// @brief Fills the table from @p finder and returns the first name it misses, or null.
            [[nodiscard]] const char* find(SushiSYCL::FunctionFinder& finder)
            {
                return finder.find(destroy_instance, "vkDestroyInstance")
                    .find(enumerate_physical_devices, "vkEnumeratePhysicalDevices")
                    .find(get_properties, "vkGetPhysicalDeviceProperties2")
                    .find(get_queue_families, "vkGetPhysicalDeviceQueueFamilyProperties")
                    .find(get_memory_properties, "vkGetPhysicalDeviceMemoryProperties")
                    .find(create_device, "vkCreateDevice")
                    .find(destroy_device, "vkDestroyDevice")
                    .find(get_queue, "vkGetDeviceQueue")
                    .find(wait_for_device, "vkDeviceWaitIdle")
                    .find(wait_for_queue, "vkQueueWaitIdle")
                    .find(submit, "vkQueueSubmit")
                    .find(create_buffer, "vkCreateBuffer")
                    .find(destroy_buffer, "vkDestroyBuffer")
                    .find(get_memory_needs, "vkGetBufferMemoryRequirements")
                    .find(allocate_memory, "vkAllocateMemory")
                    .find(free_memory, "vkFreeMemory")
                    .find(bind_memory, "vkBindBufferMemory")
                    .find(map_memory, "vkMapMemory")
                    .find(create_semaphore, "vkCreateSemaphore")
                    .find(destroy_semaphore, "vkDestroySemaphore")
                    .find(wait_semaphores, "vkWaitSemaphores")
                    .find(create_command_pool, "vkCreateCommandPool")
                    .find(destroy_command_pool, "vkDestroyCommandPool")
                    .find(allocate_command_buffers, "vkAllocateCommandBuffers")
                    .find(begin_recording, "vkBeginCommandBuffer")
                    .find(end_recording, "vkEndCommandBuffer")
                    .find(record_fill, "vkCmdFillBuffer")
                    .find(record_copy, "vkCmdCopyBuffer")
                    .find(record_barrier, "vkCmdPipelineBarrier")
                    .missing();
            }
    };

    /// @brief Calls @p function and throws, with its name, when it does not succeed.
    template <typename Signature, typename... Arguments>
    void call(const SushiSYCL::NamedFunction<Signature>& function, Arguments... arguments)
    {
        const Vulkan::Result result = function(arguments...);
        if (result != Vulkan::Result::Success)
        {
            throw std::runtime_error(std::string(function.name()) + " answered " +
                                     std::to_string(static_cast<int>(result)));
        }
    }
} // namespace VulkanInterop
