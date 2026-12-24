/**************************************************************************/
/* cuda_streams.hpp                                                       */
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
 * @file cuda_streams.hpp
 * @brief Declares CudaStreams, the streams of an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

#include <SushiSYCL/cuda_interface/driver_streams.hpp>

#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Adds CUDA's copies to the calls it shares with HIP.
    class CudaStreams final : public CudaInterface::DriverStreams<CudaVendor>
    {
        public:
            /// @brief Calls the driver through @p device and asks for its limits.
            explicit CudaStreams(std::shared_ptr<const CudaDevice> device);

            Status copy(GpuBackend::StreamHandle stream, void* destination, const void* source,
                        std::size_t size) override;

            Status copy_rows(GpuBackend::StreamHandle stream,
                             const GpuBackend::RowCopy& rows) override;
    };
} // namespace SushiSYCL::CudaBackend
