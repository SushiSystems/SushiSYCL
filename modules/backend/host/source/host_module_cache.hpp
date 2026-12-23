/**************************************************************************/
/* host_module_cache.hpp                                                  */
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
 * @file host_module_cache.hpp
 * @brief Declares the host device's answer to device images, which it never runs.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/backend_interface/module_cache.hpp>

namespace SushiSYCL::HostBackend
{
    /// @brief Finds no kernel in an image: a host kernel is code of the consumer's own binary.
    class HostModuleCache final : public Runtime::ModuleCache
    {
        public:
            [[nodiscard]] Result<Runtime::KernelHandle> find_kernel(const DeviceImage::Image& image,
                                                                    std::string_view name) override;
            void release(const DeviceImage::Image& image) noexcept override;
    };
} // namespace SushiSYCL::HostBackend
