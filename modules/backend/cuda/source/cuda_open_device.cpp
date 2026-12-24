/**************************************************************************/
/* cuda_open_device.cpp                                                   */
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
 * @file cuda_open_device.cpp
 * @brief Opens a device of CUDA and enters it before a call.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_open_device.hpp"

#include <utility>

namespace SushiSYCL::CudaBackend
{
    Result<std::shared_ptr<const CudaOpenDevice>>
    CudaOpenDevice::open(std::shared_ptr<const CudaApi> api, int device)
    {
        std::shared_ptr<CudaOpenDevice> opened(new CudaOpenDevice(std::move(api), device));
        const CudaApi& functions = opened->api();
        if (const int error = functions.primary_context_retain(&opened->context_, device);
            error != 0)
        {
            opened->context_ = nullptr;
            log_cuda_error(functions, "cuDevicePrimaryCtxRetain", error);
            return GpuBackend::driver_status(error);
        }
        return std::shared_ptr<const CudaOpenDevice>(std::move(opened));
    }

    CudaOpenDevice::CudaOpenDevice(std::shared_ptr<const CudaApi> api, int number) noexcept
        : api_(std::move(api)), number_(number)
    {
    }

    CudaOpenDevice::~CudaOpenDevice()
    {
        if (context_ == nullptr)
        {
            return;
        }
        if (const int error = api_->primary_context_release(number_); error != 0)
        {
            log_cuda_error(*api_, "cuDevicePrimaryCtxRelease", error);
        }
    }

    Status CudaOpenDevice::enter() const
    {
        void* current = nullptr;
        if (api_->context_get_current(&current) == 0 && current == context_)
        {
            return Status::Ok;
        }
        const int error = api_->context_set_current(context_);
        if (error != 0)
        {
            log_cuda_error(*api_, "cuCtxSetCurrent", error);
        }
        return GpuBackend::driver_status(error);
    }
} // namespace SushiSYCL::CudaBackend
