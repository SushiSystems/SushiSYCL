/**************************************************************************/
/* external_semaphore_handle_type.hpp                                     */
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
 * @file external_semaphore_handle_type.hpp
 * @brief Declares the kinds of handles to semaphores of another interface.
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
            /// @brief Names a kind of handle to a semaphore.
            enum class external_semaphore_handle_type : std::uint32_t
            {
                opaque_fd = 0,                /**< Is a binary semaphore of Vulkan on Linux. */
                win32_nt_handle = 1,          /**< Is a binary semaphore of Vulkan on Windows. */
                win32_nt_dx12_fence = 2,      /**< Is a fence of Direct3D 12. */
                timeline_fd = 3,              /**< Is a timeline semaphore of Vulkan on Linux. */
                timeline_win32_nt_handle = 4, /**< Is a timeline semaphore of Vulkan on Windows. */
                win32_nt_dx11_fence = 5,      /**< Is a fence of Direct3D 11. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Returns whether a semaphore of @p type counts, instead of being signalled or not.
    [[nodiscard]] constexpr bool
    counts(sycl::ext::oneapi::experimental::external_semaphore_handle_type type) noexcept
    {
        using Type = sycl::ext::oneapi::experimental::external_semaphore_handle_type;
        return type != Type::opaque_fd && type != Type::win32_nt_handle;
    }
} // namespace SushiSYCL::Api
