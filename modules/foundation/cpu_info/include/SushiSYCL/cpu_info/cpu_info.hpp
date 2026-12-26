/**************************************************************************/
/* cpu_info.hpp                                                           */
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
 * @file cpu_info.hpp
 * @brief Declares what the machine's CPU is called and how large it is.
 * @author Mustafa Garip
 * @see modules/foundation/cpu_info/README.md
 */

#pragma once

#include <cstdint>
#include <string>

namespace SushiSYCL
{
    /// @brief Describes the CPU of this machine.
    struct CpuInfo
    {
            std::string name;         /**< Names the model, or the instruction set. */
            std::string vendor;       /**< Names the maker, or is `unknown`. */
            std::string architecture; /**< Names the instruction set, such as `x86_64`. */
            std::uint32_t
                hardware_threads{};       /**< Counts the threads it runs at once; at least 1. */
            std::uint64_t memory_bytes{}; /**< Holds the size of the physical memory, or 0 when the
                                                   system does not say. */
            std::uint64_t
                cache_bytes{}; /**< Holds the size of the largest cache one thread reaches, or 0
                                              when the system does not say. */
            std::uint64_t cache_line_bytes{}; /**< Holds the size of its lines, or 0. */
            std::uint32_t clock_mhz{};        /**< Holds its highest frequency, or 0. */
            std::uint32_t vector_bytes{};     /**< Holds the size of a vector register. */
    };

    /// @brief Reads the CPU of this machine from the operating system.
    [[nodiscard]] CpuInfo read_cpu_info();
} // namespace SushiSYCL
