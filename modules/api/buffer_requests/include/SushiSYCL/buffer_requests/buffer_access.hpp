/**************************************************************************/
/* buffer_access.hpp                                                      */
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
 * @file buffer_access.hpp
 * @brief Defines what a command or the host does with bytes of a buffer.
 * @author Mustafa Garip
 * @see modules/api/buffer_requests/README.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::Api
{
    class SharedBuffer;

    /// @brief Names bytes of a buffer and what a command, or the host, does with them.
    struct BufferAccess
    {
            SharedBuffer* buffer = nullptr; /**< Points to the buffer, which outlives the use. */
            std::size_t begin = 0;          /**< Counts the bytes before them. */
            std::size_t size = 0;           /**< Counts them. */
            bool is_on_host = false;        /**< Says whether it uses the host's copy. */
            bool needs_data = true;         /**< Says whether that copy must hold the data first. */
            bool writes = false;            /**< Says whether the data changes. */
    };
} // namespace SushiSYCL::Api
