/**************************************************************************/
/* cuda_graphs.hpp                                                        */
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
 * @file cuda_graphs.hpp
 * @brief Declares CudaGraphs, the graphs of an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/cuda_interface/driver_graphs.hpp>

#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Adds CUDA's nodes for copies and sets to the calls it shares with HIP.
    class CudaGraphs final : public CudaInterface::DriverGraphs<CudaVendor>
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit CudaGraphs(std::shared_ptr<const CudaDevice> device) noexcept;

            [[nodiscard]] bool can_replace(const GpuBackend::DriverCommand& now,
                                           const GpuBackend::DriverCommand& next) override;

        private:
            Status add(const CudaInterface::NodePlace& place,
                       const GpuBackend::ByteCopy& copy) override;
            Status add(const CudaInterface::NodePlace& place,
                       const GpuBackend::RowCopy& rows) override;
            Status add(const CudaInterface::NodePlace& place,
                       const GpuBackend::ByteSet& set) override;
            Status change(const CudaInterface::LaunchedNode& place,
                          const GpuBackend::ByteCopy& copy) override;
            Status change(const CudaInterface::LaunchedNode& place,
                          const GpuBackend::ByteSet& set) override;
    };
} // namespace SushiSYCL::CudaBackend
