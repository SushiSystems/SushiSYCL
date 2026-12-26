/**************************************************************************/
/* host_target.hpp                                                        */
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
 * @file host_target.hpp
 * @brief Declares the target that runs kernels on the CPU of the program.
 * @author Mustafa Garip
 * @see modules/compiler/host_target/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/driver/device_target.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief The target `host`: its kernels are compiled by the host pass, which needs one macro.
    class HostTarget final : public DeviceTarget
    {
        public:
            /// @brief Returns `host`.
            [[nodiscard]] std::string_view spelling() const noexcept override;

            /// @brief Returns whether @p name is `host`.
            [[nodiscard]] bool claims(std::string_view name) const noexcept override;

            /// @brief Returns `host`, whose code runs on every machine of the host's system.
            [[nodiscard]] std::vector<std::string> portable_names() const override;

            /// @brief Returns `host`: every machine has a CPU, whatever @p devices holds.
            [[nodiscard]] std::vector<std::string>
            names_on(const std::vector<MachineDevice>& devices) const override;

            /// @brief Returns the macro that makes a launch instantiate the host's copy of a kernel.
            [[nodiscard]] std::vector<std::string> host_pass_macros() const override;

            /// @brief Returns null, since the host pass compiles the kernels.
            [[nodiscard]] const DeviceCompiler* device_compiler() const noexcept override;
    };
} // namespace SushiSYCL::Compiler
