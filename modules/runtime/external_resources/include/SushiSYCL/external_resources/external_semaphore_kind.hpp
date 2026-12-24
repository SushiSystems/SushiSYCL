/**************************************************************************/
/* external_semaphore_kind.hpp                                            */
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
 * @file external_semaphore_kind.hpp
 * @brief Declares the kinds of handles to shared semaphores.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Names a kind of handle; the numbers are those of the extension's enumeration.
    enum class ExternalSemaphoreKind : std::uint32_t
    {
        FileDescriptor = 0,         /**< Is a binary semaphore of Vulkan on Linux. */
        NtHandle = 1,               /**< Is a binary semaphore of Vulkan on Windows. */
        D3d12Fence = 2,             /**< Is a fence of Direct3D 12. */
        TimelineFileDescriptor = 3, /**< Is a timeline semaphore of Vulkan on Linux. */
        TimelineNtHandle = 4,       /**< Is a timeline semaphore of Vulkan on Windows. */
        D3d11Fence = 5,             /**< Is a fence of Direct3D 11. */
    };

    /// @brief Returns whether a semaphore of @p kind counts, instead of being signalled or not.
    [[nodiscard]] constexpr bool counts(ExternalSemaphoreKind kind) noexcept
    {
        return kind != ExternalSemaphoreKind::FileDescriptor &&
               kind != ExternalSemaphoreKind::NtHandle;
    }
} // namespace SushiSYCL::Runtime
