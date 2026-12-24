/**************************************************************************/
/* hip_graphs.hpp                                                         */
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
 * @file hip_graphs.hpp
 * @brief Declares HipGraphs, the graphs of an AMD GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/cuda_interface/driver_graphs.hpp>

#include "hip_vendor.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Adds HIP's nodes for copies and sets to the calls it shares with CUDA.
    class HipGraphs final : public CudaInterface::DriverGraphs<HipVendor>
    {
        public:
            /// @brief Calls HIP through @p device.
            explicit HipGraphs(std::shared_ptr<const HipDevice> device) noexcept;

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
} // namespace SushiSYCL::HipBackend
