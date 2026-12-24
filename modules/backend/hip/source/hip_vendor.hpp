/**************************************************************************/
/* hip_vendor.hpp                                                         */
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
 * @file hip_vendor.hpp
 * @brief Declares HipVendor, what is HIP's own in the interface it shares with CUDA.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>

#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>
#include <SushiSYCL/hip/driver_api.hpp>

#include "hip_context.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Is the `CudaInterface::Vendor` of AMD.
    struct HipVendor
    {
            using Api = HipApi;             /**< Holds the functions. */
            using Attribute = HipAttribute; /**< Numbers the properties of a device. */
            using Context = HipContext;     /**< Is what a call has to be made in. */

            static constexpr std::string_view K_NAME = "AMD"; /**< Names the GPUs. */
            static constexpr std::uintptr_t K_LAUNCH_END =
                SushiSYCL::HipBackend::K_LAUNCH_END; /**< Ends the options of a launch. */

            static constexpr int K_PEER_ATOMICS =
                SushiSYCL::HipBackend::K_PEER_ATOMICS; /**< Asks for atomics on a peer. */
    };

    static_assert(CudaInterface::Vendor<HipVendor>);

    /// @brief Is an open AMD GPU.
    using HipDevice = CudaInterface::OpenDevice<HipVendor>;
} // namespace SushiSYCL::HipBackend
