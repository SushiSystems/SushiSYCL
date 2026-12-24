/**************************************************************************/
/* cuda_vendor.hpp                                                        */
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
 * @file cuda_vendor.hpp
 * @brief Declares CudaVendor, what is CUDA's own in the interface it shares with HIP.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>

#include "cuda_context.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Is the `CudaInterface::Vendor` of NVIDIA.
    struct CudaVendor
    {
            using Api = CudaApi;             /**< Holds the functions. */
            using Attribute = CudaAttribute; /**< Numbers the properties of a device. */
            using Context = CudaContext;     /**< Is what a call has to be made in. */

            static constexpr std::string_view K_NAME = "NVIDIA"; /**< Names the GPUs. */
            static constexpr std::uintptr_t K_LAUNCH_END =
                SushiSYCL::CudaBackend::K_LAUNCH_END; /**< Ends the options of a launch. */

            static constexpr int K_PEER_ATOMICS =
                SushiSYCL::CudaBackend::K_PEER_ATOMICS; /**< Asks for atomics on a peer. */
    };

    static_assert(CudaInterface::Vendor<CudaVendor>);

    /// @brief Is an open NVIDIA GPU.
    using CudaDevice = CudaInterface::OpenDevice<CudaVendor>;
} // namespace SushiSYCL::CudaBackend
