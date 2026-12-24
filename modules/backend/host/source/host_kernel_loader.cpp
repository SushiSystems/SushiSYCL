/**************************************************************************/
/* host_kernel_loader.cpp                                                 */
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
 * @file host_kernel_loader.cpp
 * @brief Defines the loader of kernels that are code of the program.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_kernel_loader.hpp"

namespace SushiSYCL::HostBackend
{
    Result<Runtime::KernelHandle> HostKernelLoader::load(const Runtime::KernelCode& code)
    {
        if (code.host_kernel == nullptr)
        {
            return Status::Unsupported;
        }
        return static_cast<Runtime::KernelHandle>(code.host_kernel);
    }

    Result<Runtime::KernelFacts> HostKernelLoader::describe(Runtime::KernelHandle /*kernel*/)
    {
        return Runtime::KernelFacts{};
    }

    void HostKernelLoader::release(const DeviceImage::Image& /*image*/) noexcept
    {
    }
} // namespace SushiSYCL::HostBackend
