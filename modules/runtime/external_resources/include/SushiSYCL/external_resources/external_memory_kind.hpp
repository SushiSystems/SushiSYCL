/**************************************************************************/
/* external_memory_kind.hpp                                               */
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
 * @file external_memory_kind.hpp
 * @brief Declares the kinds of handles to shared memory.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Names a kind of handle; the numbers are those of the extension's enumeration.
    enum class ExternalMemoryKind : std::uint32_t
    {
        FileDescriptor = 0, /**< Is an opaque file descriptor of Vulkan. */
        NtHandle = 1,       /**< Is an opaque NT handle of Vulkan. */
        D3d12Resource = 2,  /**< Is a resource of Direct3D 12. */
        DmaBuffer = 3,      /**< Is a dma-buf. */
        D3d11Resource = 4,  /**< Is a resource of Direct3D 11. */
    };
} // namespace SushiSYCL::Runtime
