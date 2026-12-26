/**************************************************************************/
/* system_cpu.hpp                                                         */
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
 * @file system_cpu.hpp
 * @brief Declares what each operating system answers about the CPU.
 * @author Mustafa Garip
 * @see modules/foundation/cpu_info/README.md
 */

#pragma once

#include <cstdint>
#include <string>

namespace SushiSYCL::Detail
{
    /// @brief Returns the model name as the system gives it, or an empty string.
    [[nodiscard]] std::string read_cpu_name();

    /// @brief Returns the maker's identifier as the system gives it, or an empty string.
    [[nodiscard]] std::string read_cpu_vendor();

    /// @brief Returns the name of the instruction set the system runs on.
    [[nodiscard]] std::string read_architecture();

    /// @brief Describes a cache of data; both sizes are 0 when the system does not say.
    struct CacheSize
    {
            std::uint32_t level = 0;      /**< Counts from the core outwards. */
            std::uint64_t bytes = 0;      /**< Holds the size of the cache. */
            std::uint64_t line_bytes = 0; /**< Holds the size of its lines. */
    };

    /// @brief Returns the outermost cache of the first processor.
    [[nodiscard]] CacheSize read_last_cache();

    /// @brief Returns the size of the physical memory in bytes, or 0.
    [[nodiscard]] std::uint64_t read_memory_bytes();

    /// @brief Returns the highest frequency of the first processor in MHz, or 0.
    [[nodiscard]] std::uint32_t read_clock_mhz();

    /// @brief Counts the bytes of the vector registers of SSE2 and Advanced SIMD, which every
    /// processor of the two instruction sets has.
    inline constexpr std::uint32_t K_LEAST_VECTOR_BYTES = 16;

    /// @brief Counts the bytes of the vector registers of AVX2.
    inline constexpr std::uint32_t K_AVX2_VECTOR_BYTES = 32;

    /// @brief Counts the bytes of the vector registers of AVX-512.
    inline constexpr std::uint32_t K_AVX512_VECTOR_BYTES = 64;

    /// @brief Returns the size of the largest vector registers programs may use here, in bytes.
    [[nodiscard]] std::uint32_t read_vector_bytes();
} // namespace SushiSYCL::Detail
