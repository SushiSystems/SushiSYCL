/**************************************************************************/
/* external_mem_handle_type.hpp                                           */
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
 * @file external_mem_handle_type.hpp
 * @brief Declares the kinds of handles to memory of another interface.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <cstdint>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names a kind of handle to memory.
            enum class external_mem_handle_type : std::uint32_t
            {
                opaque_fd = 0,              /**< Is an opaque file descriptor of Vulkan. */
                win32_nt_handle = 1,        /**< Is an opaque NT handle of Vulkan. */
                win32_nt_dx12_resource = 2, /**< Is a resource of Direct3D 12. */
                dma_buf = 3,                /**< Is a dma-buf of Linux. */
                win32_nt_dx11_resource = 4, /**< Is a resource of Direct3D 11. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
