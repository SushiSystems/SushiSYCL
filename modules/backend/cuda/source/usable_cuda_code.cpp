/**************************************************************************/
/* usable_cuda_code.cpp                                                   */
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
 * @file usable_cuda_code.cpp
 * @brief Orders the code of an image for an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/usable_cuda_code.hpp>

#include <algorithm>
#include <charconv>
#include <optional>
#include <string_view>
#include <system_error>

#include <SushiSYCL/target_nvptx/nvptx_generic_name.hpp>

namespace SushiSYCL::CudaBackend
{
    namespace
    {
        constexpr DeviceImage::PayloadKind K_CUBIN{'C', 'U', 'B', 'N'};
        constexpr DeviceImage::PayloadKind K_PTX{'P', 'T', 'X', ' '};

        /// @brief Holds one payload with the compute capability it was compiled for.
        struct Candidate
        {
                int capability;              /**< Is the capability of its target. */
                bool is_ptx;                 /**< Says the driver still compiles it. */
                GpuBackend::CodeBytes bytes; /**< Holds the code. */
        };

        /// @brief Returns the compute capability the target @p name names, or nothing for a target
        /// of another vendor.
        std::optional<int> capability_of(std::string_view name) noexcept
        {
            constexpr std::string_view K_PREFIX = "nvidia_gpu_sm_";
            if (!name.starts_with(K_PREFIX))
            {
                return std::nullopt;
            }
            name = name.substr(0, TargetNvptx::architecture_name_size(name.data(), name.size()));
            name.remove_prefix(K_PREFIX.size());
            int capability = 0;
            const auto [end, error] =
                std::from_chars(name.data(), name.data() + name.size(), capability);
            return error == std::errc{} && end == name.data() + name.size()
                       ? std::optional(capability)
                       : std::nullopt;
        }
    } // namespace

    std::vector<GpuBackend::CodeBytes> usable_cuda_code(const DeviceImage::Image& image,
                                                        int capability)
    {
        std::vector<Candidate> candidates;
        for (const DeviceImage::ImageTarget& target : image.targets)
        {
            const std::optional<int> compiled_for = capability_of(target.name);
            if (!compiled_for || *compiled_for > capability)
            {
                continue;
            }
            for (const DeviceImage::Payload& payload : target.payloads)
            {
                const bool is_ptx = payload.kind == K_PTX;
                const bool is_native =
                    payload.kind == K_CUBIN && *compiled_for / 10 == capability / 10;
                if (is_ptx || is_native)
                {
                    candidates.push_back({*compiled_for, is_ptx, payload.bytes});
                }
            }
        }
        std::ranges::stable_sort(candidates,
                                 [](const Candidate& left, const Candidate& right)
                                 {
                                     return left.is_ptx != right.is_ptx
                                                ? right.is_ptx
                                                : left.capability > right.capability;
                                 });
        std::vector<GpuBackend::CodeBytes> codes;
        codes.reserve(candidates.size());
        for (const Candidate& candidate : candidates)
        {
            codes.push_back(candidate.bytes);
        }
        return codes;
    }
} // namespace SushiSYCL::CudaBackend
