/**************************************************************************/
/* cuda_context.cpp                                                       */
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
 * @file cuda_context.cpp
 * @brief Takes, enters and releases the primary context of a device.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_context.hpp"

#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    using CudaInterface::checked;

    CudaContext::CudaContext(const CudaApi& api, int device) noexcept : api_(api), device_(device)
    {
    }

    CudaContext::~CudaContext()
    {
        if (context_ != nullptr)
        {
            static_cast<void>(checked<CudaVendor>(api_, api_.primary_context_release.name(),
                                                  api_.primary_context_release(device_)));
        }
    }

    void* CudaContext::current(const CudaApi& api) noexcept
    {
        void* context = nullptr;
        return api.context_get_current(&context) == 0 ? context : nullptr;
    }

    void CudaContext::restore(const CudaApi& api, void* previous) noexcept
    {
        static_cast<void>(api.context_set_current(previous));
    }

    Status CudaContext::open()
    {
        void* context = nullptr;
        const Status status = checked<CudaVendor>(api_, api_.primary_context_retain.name(),
                                                  api_.primary_context_retain(&context, device_));
        context_ = status == Status::Ok ? context : nullptr;
        return status;
    }

    Status CudaContext::enter() const
    {
        return current(api_) == context_
                   ? Status::Ok
                   : checked<CudaVendor>(api_, api_.context_set_current.name(),
                                         api_.context_set_current(context_));
    }

    void* CudaContext::handle() const noexcept
    {
        return context_;
    }
} // namespace SushiSYCL::CudaBackend
