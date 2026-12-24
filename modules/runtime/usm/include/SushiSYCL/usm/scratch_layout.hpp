/**************************************************************************/
/* scratch_layout.hpp                                                     */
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
 * @file scratch_layout.hpp
 * @brief Says where the counters and the bytes of borrowed memory lie.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/usm/scratch_block.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Aligns a block and its bytes.
    inline constexpr std::uint64_t K_SCRATCH_ALIGNMENT = 64;

    /// @brief Returns @p size with what is missing to the next aligned place.
    [[nodiscard]] constexpr std::uint64_t scratch_aligned(std::uint64_t size) noexcept
    {
        return (size + K_SCRATCH_ALIGNMENT - 1) / K_SCRATCH_ALIGNMENT * K_SCRATCH_ALIGNMENT;
    }

    /// @brief Returns how many bytes a block of @p counters and @p bytes takes, so that the next one
    /// behind it is aligned.
    [[nodiscard]] constexpr std::uint64_t scratch_size(std::uint64_t counters,
                                                       std::uint64_t bytes) noexcept
    {
        return scratch_aligned(counters * sizeof(std::uint32_t)) + scratch_aligned(bytes);
    }

    /// @brief Returns the parts of the block at @p memory that has @p counters.
    /// @pre @p memory is aligned to `K_SCRATCH_ALIGNMENT`.
    [[nodiscard]] inline ScratchBlock scratch_block(void* memory, std::uint64_t counters) noexcept
    {
        return {static_cast<std::uint32_t*>(memory),
                static_cast<std::byte*>(memory) + scratch_size(counters, 0)};
    }
} // namespace SushiSYCL::Runtime
