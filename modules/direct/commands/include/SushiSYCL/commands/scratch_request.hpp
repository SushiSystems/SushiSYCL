/**************************************************************************/
/* scratch_request.hpp                                                    */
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
 * @file scratch_request.hpp
 * @brief Declares the memory a kernel borrows from its queue.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace SushiSYCL
{
    /// @brief Counts the memory a kernel borrows.
    struct ScratchSize
    {
            std::uint64_t counters = 0; /**< Counts the counters. */
            std::uint64_t bytes = 0;    /**< Counts the bytes of any content. */
    };

    /// @brief Points to memory of a queue, which its kernels use one after the other.
    struct ScratchMemory
    {
            /// @brief Aligns the bytes.
            static constexpr std::size_t K_ALIGNMENT = 64;

            std::uint32_t* counters = nullptr; /**< Points to the counters, all 0; the kernel leaves
                                                  them at 0. */
            void* bytes = nullptr;             /**< Points to the bytes. */
    };

    /// @brief Asks for memory and says how the kernel object learns where it is.
    struct ScratchRequest
    {
            /// @brief Writes @p memory into the kernel object @p argument points to.
            using Place = void (*)(void* argument, const ScratchMemory& memory);

            ScratchSize size;      /**< Counts the memory. */
            Place place = nullptr; /**< Is called before the kernel object is copied; null for a
                                      kernel that borrows none. */
    };
} // namespace SushiSYCL
