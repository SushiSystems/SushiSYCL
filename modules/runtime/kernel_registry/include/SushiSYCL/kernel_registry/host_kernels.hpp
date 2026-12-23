/**************************************************************************/
/* host_kernels.hpp                                                       */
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
 * @file host_kernels.hpp
 * @brief Declares the capability of a backend that runs the code of the program itself.
 * @author Mustafa Garip
 * @see modules/runtime/kernel_registry/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Runs kernels the host pass compiled into the program; any thread may call it.
    class HostKernelCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "host_kernels";

            virtual ~HostKernelCapability() = default;

            /// @brief Returns the handle that launches @p kernel.
            [[nodiscard]] virtual KernelHandle
            handle_of(const TargetHost::HostKernel& kernel) const noexcept = 0;
    };
} // namespace SushiSYCL::Runtime
