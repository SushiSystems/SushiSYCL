/**************************************************************************/
/* external_descriptions.cpp                                              */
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
 * @file external_descriptions.cpp
 * @brief Describes shared objects to CUDA and HIP.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/external_descriptions.hpp>

namespace SushiSYCL::CudaInterface
{
    namespace
    {
        using Runtime::ExternalMemoryKind;
        using Runtime::ExternalSemaphoreKind;

        /// @brief Returns @p resource as a description holds it.
        SharedObject object_of(const Runtime::ExternalResource& resource, bool is_file) noexcept
        {
            SharedObject object;
            if (is_file)
            {
                object.file_descriptor = resource.file_descriptor;
            }
            else
            {
                object.nt = {resource.handle, resource.name};
            }
            return object;
        }

        /// @brief Returns the drivers' number of @p kind, or 0 for one that is not offered.
        int number_of(ExternalMemoryKind kind) noexcept
        {
            constexpr int K_OPAQUE_FD = 1;
            constexpr int K_OPAQUE_WIN32 = 2;
            switch (kind)
            {
                case ExternalMemoryKind::FileDescriptor: return K_OPAQUE_FD;
                case ExternalMemoryKind::NtHandle: return K_OPAQUE_WIN32;
                default: return 0;
            }
        }

        /// @brief Returns the drivers' number of @p kind, or 0 for one that is not offered.
        int number_of(ExternalSemaphoreKind kind) noexcept
        {
            constexpr int K_OPAQUE_FD = 1;
            constexpr int K_OPAQUE_WIN32 = 2;
            constexpr int K_TIMELINE_FD = 9;
            constexpr int K_TIMELINE_WIN32 = 10;
            switch (kind)
            {
                case ExternalSemaphoreKind::FileDescriptor: return K_OPAQUE_FD;
                case ExternalSemaphoreKind::NtHandle: return K_OPAQUE_WIN32;
                case ExternalSemaphoreKind::TimelineFileDescriptor: return K_TIMELINE_FD;
                case ExternalSemaphoreKind::TimelineNtHandle: return K_TIMELINE_WIN32;
                default: return 0;
            }
        }
    } // namespace

    Result<MemoryHandleDescription>
    describe_memory(const Runtime::ExternalMemoryRequest& request) noexcept
    {
        MemoryHandleDescription description;
        description.kind = number_of(request.kind);
        if (description.kind == 0)
        {
            return Status::Unsupported;
        }
        description.object =
            object_of(request.resource, request.kind == ExternalMemoryKind::FileDescriptor);
        description.size = request.size;
        return description;
    }

    Result<SemaphoreHandleDescription>
    describe_semaphore(const Runtime::ExternalSemaphoreRequest& request) noexcept
    {
        SemaphoreHandleDescription description;
        description.kind = number_of(request.kind);
        if (description.kind == 0)
        {
            return Status::Unsupported;
        }
        const bool is_file = request.kind == ExternalSemaphoreKind::FileDescriptor ||
                             request.kind == ExternalSemaphoreKind::TimelineFileDescriptor;
        description.object = object_of(request.resource, is_file);
        return description;
    }
} // namespace SushiSYCL::CudaInterface
