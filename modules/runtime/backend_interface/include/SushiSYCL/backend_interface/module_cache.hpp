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
#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Loads the code of device images for one device; any thread may call it.
    class ModuleCache
    {
        public:
            virtual ~ModuleCache() = default;

            /**
             * @brief Returns the handle of the kernel @p name of @p image, loading its code at the
             *        first call.
             *
             * @p image is known by its address, so it stays where it is until it is released.
             *
             * @return `Status::Unsupported` when no payload of the image runs on the device.
             */
            [[nodiscard]] virtual Result<KernelHandle> find_kernel(const DeviceImage::Image& image,
                                                                   std::string_view name) = 0;

            /// @brief Unloads what @p image loaded, if anything; its handles are no longer valid.
            virtual void release(const DeviceImage::Image& image) noexcept = 0;
    };
} // namespace SushiSYCL::Runtime
