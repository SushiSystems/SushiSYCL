/**************************************************************************/
/* unit_descriptors.hpp                                                   */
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
 * @file unit_descriptors.hpp
 * @brief Asks an Intel GPU how many parts it has.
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
            /// @brief Asks for the width of the arithmetic of an execution unit.
            struct gpu_eu_simd_width
                : SushiSYCL::Extension::OptionalNumber<gpu_eu_simd_width, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "gpu_eu_simd_width";
            };

            /// @brief Counts the execution units.
            struct gpu_eu_count : SushiSYCL::Extension::OptionalNumber<gpu_eu_count, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "gpu_eu_count";
            };

            /// @brief Counts the slices.
            struct gpu_slices : SushiSYCL::Extension::OptionalNumber<gpu_slices, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "gpu_slices";
            };

            /// @brief Counts the subslices of a slice.
            struct gpu_subslices_per_slice
                : SushiSYCL::Extension::OptionalNumber<gpu_subslices_per_slice, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "gpu_subslices_per_slice";
            };

            /// @brief Counts the execution units of a subslice.
            struct gpu_eu_count_per_subslice
                : SushiSYCL::Extension::OptionalNumber<gpu_eu_count_per_subslice, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "gpu_eu_count_per_subslice";
            };

            /// @brief Counts the threads of an execution unit.
            struct gpu_hw_threads_per_eu
                : SushiSYCL::Extension::OptionalNumber<gpu_hw_threads_per_eu, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "gpu_hw_threads_per_eu";
            };
        } // namespace ext::intel::info::device
    } // namespace sushisycl_v0
} // namespace sycl
