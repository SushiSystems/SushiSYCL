/**************************************************************************/
/* arch_category.hpp                                                      */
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
 * @file arch_category.hpp
 * @brief Declares the categories of architectures and which one belongs to them.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/architectures/architecture.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names the GPUs of one maker.
            enum class arch_category : std::uint8_t
            {
                intel_gpu,  /**< Holds every `intel_gpu_*`. */
                nvidia_gpu, /**< Holds every `nvidia_gpu_*`. */
                amd_gpu,    /**< Holds every `amd_gpu_*`. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Extension
{
    /// @brief Returns the family of the architectures in @p category.
    [[nodiscard]] constexpr ArchitectureFamily
    family_of(sycl::ext::oneapi::experimental::arch_category category) noexcept
    {
        using sycl::ext::oneapi::experimental::arch_category;
        switch (category)
        {
            case arch_category::intel_gpu: return ArchitectureFamily::Intel;
            case arch_category::nvidia_gpu: return ArchitectureFamily::Nvidia;
            case arch_category::amd_gpu: return ArchitectureFamily::Amd;
        }
        return ArchitectureFamily::Unknown;
    }

    /// @brief Returns whether @p architecture belongs to @p category.
    [[nodiscard]] constexpr bool
    is_in_category(sycl::ext::oneapi::experimental::architecture architecture,
                   sycl::ext::oneapi::experimental::arch_category category) noexcept
    {
        return architecture_family(static_cast<std::uint64_t>(architecture)) == family_of(category);
    }
} // namespace SushiSYCL::Extension
