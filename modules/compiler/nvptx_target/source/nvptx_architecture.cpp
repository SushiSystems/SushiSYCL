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

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Lists the architectures with PTX's memory orders, each with PTX 8.0 or the first
        /// version that knows it.
        constexpr std::array<NvptxArchitecture, 10> K_ARCHITECTURES{{
            {"nvidia_gpu_sm_70", "sm_70", "+ptx80", "-D__SYCL_CUDA_ARCH__=700"},
            {"nvidia_gpu_sm_72", "sm_72", "+ptx80", "-D__SYCL_CUDA_ARCH__=720"},
            {"nvidia_gpu_sm_75", "sm_75", "+ptx80", "-D__SYCL_CUDA_ARCH__=750"},
            {"nvidia_gpu_sm_80", "sm_80", "+ptx80", "-D__SYCL_CUDA_ARCH__=800"},
            {"nvidia_gpu_sm_86", "sm_86", "+ptx80", "-D__SYCL_CUDA_ARCH__=860"},
            {"nvidia_gpu_sm_87", "sm_87", "+ptx80", "-D__SYCL_CUDA_ARCH__=870"},
            {"nvidia_gpu_sm_89", "sm_89", "+ptx80", "-D__SYCL_CUDA_ARCH__=890"},
            {"nvidia_gpu_sm_90", "sm_90", "+ptx80", "-D__SYCL_CUDA_ARCH__=900"},
            {"nvidia_gpu_sm_100", "sm_100", "+ptx86", "-D__SYCL_CUDA_ARCH__=1000"},
            {"nvidia_gpu_sm_120", "sm_120", "+ptx87", "-D__SYCL_CUDA_ARCH__=1200"},
        }};
    } // namespace

    const NvptxArchitecture* find_nvptx_architecture(std::string_view target_name) noexcept
    {
        const auto found =
            std::ranges::find(K_ARCHITECTURES, target_name, &NvptxArchitecture::target_name);
        return found == K_ARCHITECTURES.end() ? nullptr : &*found;
    }
} // namespace SushiSYCL::Compiler
