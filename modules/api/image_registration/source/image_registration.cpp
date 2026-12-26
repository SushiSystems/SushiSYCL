/**************************************************************************/
/* image_registration.cpp                                                 */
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
 * @file image_registration.cpp
 * @brief Implements the registration of device images with the runtime of the process.
 * @author Mustafa Garip
 * @see modules/api/image_registration/README.md
 */

#include <SushiSYCL/image_registration/image_registration.hpp>

#include <span>

#include <SushiSYCL/kernel_registry/kernel_registry.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/status/status.hpp>

#include "image_registration_log_category.hpp"

namespace SushiSYCL
{
    using Api::K_IMAGE_REGISTRATION_LOG_CATEGORY;

    ImageRegistration::ImageRegistration(const void* source, const unsigned char* bytes,
                                         std::size_t size) noexcept
        : bytes_(size == 0 ? nullptr : bytes)
    {
        if (bytes_ == nullptr)
        {
            return;
        }
        const Status status =
            Api::at_boundary("the registration of a device image",
                             [&]
                             {
                                 return Runtime::process_runtime().kernels().add(
                                     source, std::as_bytes(std::span(bytes, size)));
                             });
        // The registry has a line of its own for an image it cannot read.
        if (status == Status::OutOfHostMemory)
        {
            SY_LOG_ERROR(K_IMAGE_REGISTRATION_LOG_CATEGORY,
                         "no memory is left for the record of a device image of {} bytes; its "
                         "kernels run on no device",
                         size);
        }
    }

    ImageRegistration::~ImageRegistration()
    {
        if (bytes_ == nullptr)
        {
            return;
        }
        static_cast<void>(Api::at_boundary("the removal of a device image",
                                           [this]
                                           {
                                               Runtime::process_runtime().kernels().remove(
                                                   reinterpret_cast<const std::byte*>(bytes_));
                                               return Status::Ok;
                                           }));
    }
} // namespace SushiSYCL
