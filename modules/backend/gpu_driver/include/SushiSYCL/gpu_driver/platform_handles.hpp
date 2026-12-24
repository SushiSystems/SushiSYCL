/**************************************************************************/
/* platform_handles.hpp                                                   */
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
 * @file platform_handles.hpp
 * @brief Declares which handles Vulkan gives out on the platform the plugin runs on.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/external_resources/external_memory_kind.hpp>
#include <SushiSYCL/external_resources/external_semaphore_kind.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Returns the kind of a handle to memory.
    [[nodiscard]] Runtime::ExternalMemoryKind platform_memory_kind() noexcept;

    /// @brief Returns the kind of a handle to a binary semaphore.
    [[nodiscard]] Runtime::ExternalSemaphoreKind platform_binary_kind() noexcept;

    /// @brief Returns the kind of a handle to a timeline semaphore.
    [[nodiscard]] Runtime::ExternalSemaphoreKind platform_timeline_kind() noexcept;
} // namespace SushiSYCL::GpuBackend
