/**************************************************************************/
/* cpu_info.cpp                                                           */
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
 * @file cpu_info.cpp
 * @brief Defines the reading of the CPU over what the system answers.
 * @author Mustafa Garip
 * @see modules/foundation/cpu_info/README.md
 */

#include <SushiSYCL/cpu_info/cpu_info.hpp>

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <thread>

#include "system_cpu.hpp"

namespace SushiSYCL
{
    namespace
    {
        /// @brief Returns @p text without the blanks and null characters around it, or @p otherwise.
        std::string trimmed_or(const std::string& text, std::string otherwise)
        {
            constexpr std::string_view K_BLANKS(" \t\n\0", 4);
            const std::size_t first = text.find_first_not_of(K_BLANKS);
            if (first == std::string::npos)
            {
                return otherwise;
            }
            return text.substr(first, text.find_last_not_of(K_BLANKS) - first + 1);
        }
    } // namespace

    CpuInfo read_cpu_info()
    {
        const std::string architecture = Detail::read_architecture();
        const Detail::CacheSize cache = Detail::read_last_cache();
        return {.name = trimmed_or(Detail::read_cpu_name(), architecture),
                .vendor = trimmed_or(Detail::read_cpu_vendor(), "unknown"),
                .architecture = architecture,
                .hardware_threads = std::max(1U, std::thread::hardware_concurrency()),
                .memory_bytes = Detail::read_memory_bytes(),
                .cache_bytes = cache.bytes,
                .cache_line_bytes = cache.line_bytes,
                .clock_mhz = Detail::read_clock_mhz(),
                .vector_bytes = Detail::read_vector_bytes()};
    }
} // namespace SushiSYCL
