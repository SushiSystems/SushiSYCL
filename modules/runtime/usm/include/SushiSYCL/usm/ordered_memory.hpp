/**************************************************************************/
/* ordered_memory.hpp                                                     */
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
 * @file ordered_memory.hpp
 * @brief Declares the capability to allocate and free in the order of a stream.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#pragma once

#include <cstddef>
#include <string_view>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Allocates and frees device memory as commands of a stream; any thread may call it.
    class OrderedMemoryCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "ordered_memory";

            virtual ~OrderedMemoryCapability() = default;

            /**
             * @brief Allocates @p size bytes that the commands given to @p stream from now on may use.
             *
             * @pre @p alignment is a power of two, or 0 for the backend's own choice.
             */
            [[nodiscard]] virtual Result<void*> allocate(Stream& stream, std::size_t size,
                                                         std::size_t alignment) = 0;

            /// @brief Frees @p pointer behind the commands given to @p stream so far.
            /// @pre @p pointer came from this capability.
            virtual Status release(Stream& stream, void* pointer) = 0;
    };
} // namespace SushiSYCL::Runtime
