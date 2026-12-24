/**************************************************************************/
/* platform_handles_linux.cpp                                             */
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
 * @file platform_handles_linux.cpp
 * @brief Names the handles Vulkan gives out on Linux.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#if defined(__linux__)

namespace SushiSYCL::GpuBackend
{
    Runtime::ExternalMemoryKind platform_memory_kind() noexcept
    {
        return Runtime::ExternalMemoryKind::FileDescriptor;
    }

    Runtime::ExternalSemaphoreKind platform_binary_kind() noexcept
    {
        return Runtime::ExternalSemaphoreKind::FileDescriptor;
    }

    Runtime::ExternalSemaphoreKind platform_timeline_kind() noexcept
    {
        return Runtime::ExternalSemaphoreKind::TimelineFileDescriptor;
    }
} // namespace SushiSYCL::GpuBackend

#endif
