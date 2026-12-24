/**************************************************************************/
/* level_zero_external_memory.cpp                                         */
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
 * @file level_zero_external_memory.cpp
 * @brief Imports memory of Vulkan into Level Zero.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_external_memory.hpp"

#include <cstddef>
#include <new>
#include <utility>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "level_zero_errors.hpp"
#include "level_zero_log_category.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::handle_of;
    using GpuBackend::object_of;

    namespace
    {
        /// @brief Is imported memory: Level Zero gives it an address at once.
        struct ImportedBlock
        {
                void* address = nullptr; /**< Is where it starts. */
                std::size_t size = 0;    /**< Counts its bytes. */
        };
    } // namespace

    LevelZeroExternalMemory::LevelZeroExternalMemory(std::shared_ptr<LevelZeroContext> context,
                                                     void* device) noexcept
        : context_(std::move(context)), device_(device)
    {
    }

    Result<Runtime::ImportedMemory>
    LevelZeroExternalMemory::import_memory(const Runtime::ExternalMemoryRequest& request)
    {
        MemoryFromFile file;
        file.file_descriptor = request.resource.file_descriptor;
        MemoryFromNtObject object;
        object.handle = request.resource.handle;
        object.name = request.resource.name;
        DeviceMemoryDescription description;
        switch (request.kind)
        {
            case Runtime::ExternalMemoryKind::FileDescriptor: description.next = &file; break;
            case Runtime::ExternalMemoryKind::NtHandle: description.next = &object; break;
            default: return Status::Unsupported;
        }
        auto block = std::unique_ptr<ImportedBlock>(new (std::nothrow) ImportedBlock);
        if (block == nullptr)
        {
            return Status::OutOfHostMemory;
        }
        constexpr std::size_t K_ANY_ALIGNMENT = 0;
        block->size = request.size;
        const Status status =
            checked("zeMemAllocDevice",
                    context_->api().mem_alloc_device(context_->handle(), &description, request.size,
                                                     K_ANY_ALIGNMENT, device_, &block->address));
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<Runtime::ImportedMemory>(block.release());
    }

    Result<void*> LevelZeroExternalMemory::map(Runtime::ImportedMemory memory,
                                               const Runtime::MemoryPart& part)
    {
        const ImportedBlock& block = *object_of<ImportedBlock*>(memory);
        if (part.offset > block.size || part.size > block.size - part.offset)
        {
            SY_LOG_ERROR(K_LEVEL_ZERO_LOG_CATEGORY,
                         "{} bytes behind the first {} are outside imported memory of {} bytes; "
                         "they are not mapped",
                         part.size, part.offset, block.size);
            return Status::BackendFailure;
        }
        return static_cast<void*>(static_cast<std::byte*>(block.address) + part.offset);
    }

    Status LevelZeroExternalMemory::unmap(void* /*address*/)
    {
        return Status::Ok;
    }

    Status LevelZeroExternalMemory::release(Runtime::ImportedMemory memory)
    {
        const std::unique_ptr<ImportedBlock> block(object_of<ImportedBlock*>(memory));
        return checked("zeMemFree", context_->api().mem_free(context_->handle(), block->address));
    }
} // namespace SushiSYCL::LevelZeroBackend
