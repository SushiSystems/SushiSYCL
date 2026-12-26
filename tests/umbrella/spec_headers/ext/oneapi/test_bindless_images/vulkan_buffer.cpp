/**************************************************************************/
/* vulkan_buffer.cpp                                                      */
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
 * @file vulkan_buffer.cpp
 * @brief Makes a buffer of Vulkan and the memory behind it.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "vulkan_buffer.hpp"

#include <cstdint>
#include <vector>

#include "vulkan_platform.hpp"

namespace VulkanInterop
{
    VulkanBuffer::VulkanBuffer(const VulkanDevice& device, BufferMemory kind, std::uint64_t words)
        : device_(device), words_(words)
    {
        const VulkanFunctions& functions = device.functions();
        const bool is_shared = kind != BufferMemory::ReadByHost;

        Vulkan::SharedBuffer shared;
        shared.handle_kinds = vulkan_platform().handle_kind;
        Vulkan::BufferRequest wanted;
        wanted.next = is_shared ? &shared : nullptr;
        wanted.size = bytes();
        wanted.usage = Vulkan::K_BUFFER_TRANSFER_SOURCE | Vulkan::K_BUFFER_TRANSFER_DESTINATION;
        call(functions.create_buffer, device.handle(), &wanted, nullptr, &buffer_);

        Vulkan::MemoryNeeds needs;
        functions.get_memory_needs(device.handle(), buffer_, &needs);
        allocated_bytes_ = needs.size;

        Vulkan::DedicatedMemory dedicated;
        dedicated.buffer = buffer_;
        Vulkan::SharedMemory exported;
        exported.next = kind == BufferMemory::SharedDedicated ? &dedicated : nullptr;
        exported.handle_kinds = shared.handle_kinds;
        Vulkan::MemoryRequest request;
        request.next = is_shared ? &exported : nullptr;
        request.size = needs.size;
        request.memory_type = device.memory_type(
            needs.types, is_shared ? Vulkan::K_MEMORY_DEVICE_LOCAL
                                   : Vulkan::K_MEMORY_HOST_VISIBLE |
                                         Vulkan::K_MEMORY_HOST_COHERENT);
        call(functions.allocate_memory, device.handle(), &request, nullptr, &memory_);
        call(functions.bind_memory, device.handle(), buffer_, memory_, std::uint64_t{0});
    }

    VulkanBuffer::~VulkanBuffer()
    {
        device_.functions().destroy_buffer(device_.handle(), buffer_, nullptr);
        device_.functions().free_memory(device_.handle(), memory_, nullptr);
    }

    std::vector<std::uint32_t> VulkanBuffer::read() const
    {
        // Freeing the memory ends the mapping.
        void* address = nullptr;
        call(device_.functions().map_memory, device_.handle(), memory_, std::uint64_t{0}, bytes(),
             std::uint32_t{0}, &address);
        const auto* const first = static_cast<const std::uint32_t*>(address);
        return {first, first + words_};
    }
} // namespace VulkanInterop
