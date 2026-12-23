/**************************************************************************/
/* module_cache.hpp                                                       */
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
 * @file module_cache.hpp
 * @brief Declares the loading of a device image's code.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/kernel_loader.hpp>
#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Loads the code of device images, for a backend whose device runs no other form.
    class ModuleCache : public KernelLoader
    {
        public:
            /// @brief Returns the kernel of the first image whose code the device accepts.
            [[nodiscard]] Result<KernelHandle> load(const KernelCode& code) final
            {
                for (const DeviceImage::Image* const image : code.images)
                {
                    Result<KernelHandle> handle = find_kernel(*image, code.name);
                    if (handle.status() != Status::Unsupported)
                    {
                        return handle;
                    }
                }
                return Status::Unsupported;
            }

            /**
             * @brief Returns the handle of the kernel @p name of @p image, loading its code at the
             *        first call.
             *
             * @return `Status::Unsupported` when no payload of the image runs on the device.
             */
            [[nodiscard]] virtual Result<KernelHandle> find_kernel(const DeviceImage::Image& image,
                                                                   std::string_view name) = 0;
    };
} // namespace SushiSYCL::Runtime
