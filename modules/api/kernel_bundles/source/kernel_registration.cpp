/**************************************************************************/
/* kernel_registration.cpp                                                */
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
 * @file kernel_registration.cpp
 * @brief Implements the registration of kernels with the runtime of the process.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_registration.hpp>

#include <SushiSYCL/kernel_registry/kernel_names.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "kernel_bundles_log_category.hpp"

namespace SushiSYCL::Api
{
    KernelRegistration::KernelRegistration(const Runtime::NamedKernel& kernel) noexcept
        : kernel_(kernel)
    {
        const Status status =
            at_boundary("the registration of a kernel",
                        [this]
                        {
                            return Runtime::process_runtime().kernel_names().add(kernel_);
                        });
        if (status != Status::Ok)
        {
            SY_LOG_ERROR(K_KERNEL_BUNDLES_LOG_CATEGORY,
                         "the kernel {} is not listed: {}; it runs, and no bundle finds it",
                         kernel_.type_name, status_name(status));
        }
    }

    KernelRegistration::~KernelRegistration()
    {
        static_cast<void>(at_boundary("the removal of a kernel",
                                      [this]
                                      {
                                          Runtime::process_runtime().kernel_names().remove(kernel_);
                                          return Status::Ok;
                                      }));
    }
} // namespace SushiSYCL::Api
