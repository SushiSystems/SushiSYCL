/**************************************************************************/
/* cuda_driver.cpp                                                        */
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
 * @file cuda_driver.cpp
 * @brief Puts the driver of an NVIDIA GPU together.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_driver.hpp>

#include <utility>

#include <SushiSYCL/cuda_interface/shared_parts.hpp>

#include "cuda_graphs.hpp"
#include "cuda_modules.hpp"
#include "cuda_streams.hpp"
#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    Result<GpuBackend::GpuDriver> open_cuda_driver(std::shared_ptr<const CudaApi> api, int device)
    {
        const Result<std::shared_ptr<const CudaDevice>> opened =
            CudaDevice::open(std::move(api), device);
        if (!opened)
        {
            return opened.status();
        }
        GpuBackend::GpuDriver driver = CudaInterface::shared_parts<CudaVendor>(opened.value());
        driver.streams = std::make_unique<CudaStreams>(opened.value());
        driver.modules = std::make_unique<CudaModules>(opened.value());
        driver.graphs = std::make_unique<CudaGraphs>(opened.value());
        return driver;
    }
} // namespace SushiSYCL::CudaBackend
