/**************************************************************************/
/* level_zero_external_semaphores.cpp                                     */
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
 * @file level_zero_external_semaphores.cpp
 * @brief Lets command lists of Level Zero take turns with the queues of Vulkan.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_external_semaphores.hpp"

#include <utility>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>

#include "command_stream.hpp"
#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::handle_of;
    using GpuBackend::object_of;

    namespace
    {
        /// @brief Returns the driver's flag for @p kind, or 0 for one that is not Vulkan's.
        std::uint32_t flag_of(Runtime::ExternalSemaphoreKind kind) noexcept
        {
            switch (kind)
            {
                case Runtime::ExternalSemaphoreKind::FileDescriptor: return K_SEMAPHORE_FD;
                case Runtime::ExternalSemaphoreKind::NtHandle: return K_SEMAPHORE_WIN32;
                case Runtime::ExternalSemaphoreKind::TimelineFileDescriptor: return K_TIMELINE_FD;
                case Runtime::ExternalSemaphoreKind::TimelineNtHandle: return K_TIMELINE_WIN32;
                default: return 0;
            }
        }

        /// @brief Returns the command list of @p stream.
        void* list_of(GpuBackend::StreamHandle stream) noexcept
        {
            return object_of<CommandStream*>(stream)->list();
        }
    } // namespace

    LevelZeroExternalSemaphores::LevelZeroExternalSemaphores(
        std::shared_ptr<LevelZeroContext> context, void* device) noexcept
        : context_(std::move(context)), device_(device)
    {
    }

    Result<Runtime::ImportedSemaphore>
    LevelZeroExternalSemaphores::import_semaphore(const Runtime::ExternalSemaphoreRequest& request)
    {
        SemaphoreDescription description;
        description.kind = flag_of(request.kind);
        if (description.kind == 0)
        {
            return Status::Unsupported;
        }
        SemaphoreFromFile file;
        file.file_descriptor = request.resource.file_descriptor;
        SemaphoreFromNtObject object;
        object.handle = request.resource.handle;
        object.name = static_cast<const char*>(request.resource.name);
        const bool is_file = (description.kind & (K_SEMAPHORE_FD | K_TIMELINE_FD)) != 0;
        description.next = is_file ? static_cast<const void*>(&file) : &object;
        void* semaphore = nullptr;
        const Status status =
            checked("zeDeviceImportExternalSemaphoreExt",
                    context_->api().device_import_semaphore(device_, &description, &semaphore));
        if (status != Status::Ok)
        {
            return status;
        }
        return handle_of<Runtime::ImportedSemaphore>(semaphore);
    }

    Status LevelZeroExternalSemaphores::release(Runtime::ImportedSemaphore semaphore)
    {
        return checked("zeDeviceReleaseExternalSemaphoreExt",
                       context_->api().device_release_semaphore(object_of<void*>(semaphore)));
    }

    Status LevelZeroExternalSemaphores::wait(GpuBackend::StreamHandle stream,
                                             Runtime::ImportedSemaphore semaphore,
                                             std::uint64_t value)
    {
        void* object = object_of<void*>(semaphore);
        SemaphoreValue wanted;
        wanted.value = value;
        return checked("zeCommandListAppendWaitExternalSemaphoreExt",
                       context_->api().list_wait_semaphore(list_of(stream), 1, &object, &wanted,
                                                           nullptr, 0, nullptr));
    }

    Status LevelZeroExternalSemaphores::signal(GpuBackend::StreamHandle stream,
                                               Runtime::ImportedSemaphore semaphore,
                                               std::uint64_t value)
    {
        void* object = object_of<void*>(semaphore);
        SemaphoreValue wanted;
        wanted.type = StructureType::SemaphoreSignal;
        wanted.value = value;
        return checked("zeCommandListAppendSignalExternalSemaphoreExt",
                       context_->api().list_signal_semaphore(list_of(stream), 1, &object, &wanted,
                                                             nullptr, 0, nullptr));
    }
} // namespace SushiSYCL::LevelZeroBackend
