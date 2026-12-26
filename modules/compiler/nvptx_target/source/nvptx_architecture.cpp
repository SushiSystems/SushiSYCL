/**************************************************************************/
/* nvptx_architecture.cpp                                                 */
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
 * @file nvptx_architecture.cpp
 * @brief Implements the table of NVIDIA architectures.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#include "nvptx_architecture.hpp"

#include <algorithm>
#include <array>
#include <iterator>

#include <SushiSYCL/target_contract/architecture_number.hpp>
#include <SushiSYCL/target_nvptx/nvptx_generic_name.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Returns the number of the compute capability @p major and @p minor.
        constexpr std::uint64_t capability(std::uint64_t major, std::uint64_t minor) noexcept
        {
            return architecture_number(ArchitectureFamily::Nvidia, major, minor);
        }

        /// @brief Lists the architectures with PTX's memory orders, the oldest first, each with PTX
        /// 8.0 or the first version that knows it.
        constexpr std::array<NvptxArchitecture, 10> K_ARCHITECTURES{{
            {"nvidia_gpu_sm_70", "sm_70", "+ptx80", "-D__SYCL_CUDA_ARCH__=700",
             capability(7, 0)},
            {"nvidia_gpu_sm_72", "sm_72", "+ptx80", "-D__SYCL_CUDA_ARCH__=720",
             capability(7, 2)},
            {"nvidia_gpu_sm_75", "sm_75", "+ptx80", "-D__SYCL_CUDA_ARCH__=750",
             capability(7, 5)},
            {"nvidia_gpu_sm_80", "sm_80", "+ptx80", "-D__SYCL_CUDA_ARCH__=800",
             capability(8, 0)},
            {"nvidia_gpu_sm_86", "sm_86", "+ptx80", "-D__SYCL_CUDA_ARCH__=860",
             capability(8, 6)},
            {"nvidia_gpu_sm_87", "sm_87", "+ptx80", "-D__SYCL_CUDA_ARCH__=870",
             capability(8, 7)},
            {"nvidia_gpu_sm_89", "sm_89", "+ptx80", "-D__SYCL_CUDA_ARCH__=890",
             capability(8, 9)},
            {"nvidia_gpu_sm_90", "sm_90", "+ptx80", "-D__SYCL_CUDA_ARCH__=900",
             capability(9, 0)},
            {"nvidia_gpu_sm_100", "sm_100", "+ptx86", "-D__SYCL_CUDA_ARCH__=1000",
             capability(10, 0)},
            {"nvidia_gpu_sm_120", "sm_120", "+ptx87", "-D__SYCL_CUDA_ARCH__=1200",
             capability(12, 0)},
        }};
    } // namespace

    const NvptxArchitecture* find_nvptx_architecture(std::string_view target_name) noexcept
    {
        const std::string_view name = target_name.substr(
            0, TargetNvptx::architecture_name_size(target_name.data(), target_name.size()));
        const auto found =
            std::ranges::find(K_ARCHITECTURES, name, &NvptxArchitecture::target_name);
        return found == K_ARCHITECTURES.end() ? nullptr : &*found;
    }

    std::string nvptx_target_for(std::uint64_t gpu)
    {
        if (architecture_family(gpu) != ArchitectureFamily::Nvidia)
        {
            return {};
        }
        const auto newer =
            std::ranges::upper_bound(K_ARCHITECTURES, gpu, {}, &NvptxArchitecture::number);
        if (newer == K_ARCHITECTURES.begin())
        {
            return {};
        }
        const NvptxArchitecture& architecture = *std::prev(newer);
        const bool has_native_code =
            architecture_major(architecture.number) == architecture_major(gpu);
        return std::string(architecture.target_name) +
               (has_native_code ? "" : TargetNvptx::K_GENERIC_SUFFIX);
    }

    bool is_generic_nvptx_target(std::string_view target_name) noexcept
    {
        return TargetNvptx::architecture_name_size(target_name.data(), target_name.size()) !=
               target_name.size();
    }
} // namespace SushiSYCL::Compiler
