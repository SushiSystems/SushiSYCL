/**************************************************************************/
/* resource_handles.hpp                                                   */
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
 * @file resource_handles.hpp
 * @brief Declares the three ways to name an object of another interface.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names an object by a file descriptor of Linux.
            struct resource_fd
            {
                    int file_descriptor; /**< Is the descriptor. */
            };

            /// @brief Names an object by an NT handle of Windows.
            struct resource_win32_handle
            {
                    void* handle; /**< Is the handle. */
            };

            /// @brief Names an object by the name Windows knows it by.
            struct resource_win32_name
            {
                    const void* name; /**< Points to the name. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
