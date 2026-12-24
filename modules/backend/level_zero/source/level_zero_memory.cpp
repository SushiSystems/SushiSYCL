/**************************************************************************/
/* level_zero_memory.cpp                                                  */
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
 * @file level_zero_memory.cpp
 * @brief Allocates and frees the three kinds of memory.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_memory.hpp"

#include <utility>

#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    LevelZeroMemory::LevelZeroMemory(std::shared_ptr<LevelZeroContext> context,
                                     void* device) noexcept
        : context_(std::move(context)), device_(device)
    {
    }

    Result<void*> LevelZeroMemory::allocate(Runtime::MemoryKind kind, std::size_t size)
    {
        const LevelZeroApi& api = context_->api();
        const DeviceMemoryDescription on_device;
        const HostMemoryDescription on_host;
        void* const context = context_->handle();
        void* pointer = nullptr;
        Status status = Status::Ok;
        switch (kind)
        {
            case Runtime::MemoryKind::Device:
                status = call(api.mem_alloc_device, context, &on_device, size, K_ALIGNMENT, device_,
                              &pointer);
                break;
            case Runtime::MemoryKind::Shared:
                status = call(api.mem_alloc_shared, context, &on_device, &on_host, size,
                              K_ALIGNMENT, device_, &pointer);
                break;
            case Runtime::MemoryKind::Host:
                status = call(api.mem_alloc_host, context, &on_host, size, K_ALIGNMENT, &pointer);
                break;
        }
        if (status == Status::Ok)
        {
            return pointer;
        }
        // A size above the device's limit for one allocation is told as an unsupported one.
        return status == Status::Unsupported ? Status::OutOfDeviceMemory : status;
    }

    Status LevelZeroMemory::release(Runtime::MemoryKind /*kind*/, void* block)
    {
        return call(context_->api().mem_free, context_->handle(), block);
    }
} // namespace SushiSYCL::LevelZeroBackend
