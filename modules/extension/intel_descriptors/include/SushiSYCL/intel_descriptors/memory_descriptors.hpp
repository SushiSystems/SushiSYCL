/**************************************************************************/
/* memory_descriptors.hpp                                                 */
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
 * @file memory_descriptors.hpp
 * @brief Asks a device about its memory, as `sycl_ext_intel_device_info` does.
 * @author Mustafa Garip
 * @see modules/extension/intel_descriptors/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/intel_descriptors/optional_answer.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::intel::info::device
        {
            /// @brief Asks how many bytes of the device's memory are free now.
            struct free_memory : SushiSYCL::Extension::OptionalNumber<free_memory, std::uint64_t>
            {
                    static constexpr const char* K_QUERY = "free_memory";
            };

            /// @brief Asks how many bytes the memory moves in a second; no backend knows it.
            struct max_mem_bandwidth
                : SushiSYCL::Extension::OptionalNumber<max_mem_bandwidth, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "max_mem_bandwidth";
            };

            /// @brief Asks for the highest frequency of the memory's clock, in MHz.
            struct memory_clock_rate
                : SushiSYCL::Extension::OptionalNumber<memory_clock_rate, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "memory_clock_rate";
            };

            /// @brief Asks for the width of the bus to the memory, in bits.
            struct memory_bus_width
                : SushiSYCL::Extension::OptionalNumber<memory_bus_width, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "memory_bus_width";
            };
        } // namespace ext::intel::info::device
    } // namespace sushisycl_v0
} // namespace sycl
