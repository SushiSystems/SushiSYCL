/**************************************************************************/
/* buffer_copies.cpp                                                      */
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
 * @file buffer_copies.cpp
 * @brief Allocates and frees the copies of a buffer.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/buffer_copies.hpp>

#include <algorithm>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>

namespace SushiSYCL::Api
{
    BufferCopies::BufferCopies(const BufferRequest& request) noexcept
        : size_(request.size),
          alignment_(request.alignment),
          host_(request.host_data),
          read_only_(request.read_only)
    {
    }

    BufferCopies::~BufferCopies()
    {
        for (const DeviceCopy& copy : devices_)
        {
            static_cast<void>(copy.heap->release(copy.address));
        }
        if (host_memory_.destroy != nullptr)
        {
            host_memory_.destroy(host_memory_.data);
        }
    }

    void BufferCopies::take_over(const HostMemoryCallbacks& host_memory) noexcept
    {
        host_memory_ = host_memory;
    }

    MemoryId BufferCopies::memory_of(const QueueDevice* device)
    {
        if (device == nullptr || device->shares_host_memory)
        {
            return K_HOST_MEMORY;
        }
        const auto known = std::ranges::find(devices_, device->heap, &DeviceCopy::heap);
        const auto position = static_cast<MemoryId>(known - devices_.begin());
        if (known == devices_.end())
        {
            devices_.push_back({device->heap});
        }
        return K_FIRST_DEVICE_MEMORY + position;
    }

    Result<void*> BufferCopies::place(MemoryId memory)
    {
        if (size_ == 0)
        {
            return static_cast<void*>(nullptr);
        }
        if (!is_device_memory(memory))
        {
            const Status allocated =
                host_ == nullptr ? host_memory_.allocate(host_memory_.data, host_) : Status::Ok;
            return allocated == Status::Ok ? Result<void*>(host_) : allocated;
        }
        DeviceCopy& copy = devices_[memory - K_FIRST_DEVICE_MEMORY];
        if (copy.address == nullptr)
        {
            const Result<void*> allocated =
                copy.heap->allocate(Runtime::MemoryKind::Device, size_, alignment_);
            if (!allocated)
            {
                return allocated;
            }
            copy.address = allocated.value();
        }
        return copy.address;
    }

    const void* BufferCopies::find(MemoryId memory) const noexcept
    {
        if (is_device_memory(memory))
        {
            return devices_[memory - K_FIRST_DEVICE_MEMORY].address;
        }
        return memory == K_HOST_MEMORY ? host_ : read_only_;
    }
} // namespace SushiSYCL::Api
