/**************************************************************************/
/* host_memory_callbacks.hpp                                              */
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
 * @file host_memory_callbacks.hpp
 * @brief Hands the program's allocator to the library.
 * @author Mustafa Garip
 * @see modules/api/buffer_requests/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds an object of the program that owns the host's copy of a buffer; the library
    /// reads nothing in it.
    struct HostMemoryCallbacks
    {
            void* data = nullptr; /**< Points to the object. */
            Status (*allocate)(void* data, void*& memory) noexcept =
                nullptr; /**< Allocates the copy, once at most and only if it is needed; it uses no
                              buffer itself. */
            void (*destroy)(void* data) noexcept =
                nullptr; /**< Frees the copy and destroys the object. */
    };
} // namespace SushiSYCL::Api
