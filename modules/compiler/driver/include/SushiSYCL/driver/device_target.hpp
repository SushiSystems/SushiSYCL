/**************************************************************************/
/* device_target.hpp                                                      */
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
 * @file device_target.hpp
 * @brief Declares the interface of a target that `-fsycl-targets=` can name.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Compiler
{
    class DeviceCompiler;
    struct MachineDevice;

    /// @brief Describes what one kind of target asks of a compile.
    class DeviceTarget
    {
        public:
            virtual ~DeviceTarget() = default;

            /// @brief Returns how a compile line spells the target, for messages.
            [[nodiscard]] virtual std::string_view spelling() const noexcept = 0;

            /// @brief Returns whether @p name on a compile line means this target.
            [[nodiscard]] virtual bool claims(std::string_view name) const noexcept = 0;

            /// @brief Returns the names whose code runs on every device of this kind.
            [[nodiscard]] virtual std::vector<std::string> portable_names() const = 0;

            /// @brief Returns the names that compile for those of @p devices that are of this kind.
            [[nodiscard]] virtual std::vector<std::string>
            names_on(const std::vector<MachineDevice>& devices) const = 0;

            /// @brief Returns the macros the host pass defines when the line names this target.
            [[nodiscard]] virtual std::vector<std::string> host_pass_macros() const = 0;

            /// @brief Returns what compiles the target's kernels, or null when the host pass does.
            [[nodiscard]] virtual const DeviceCompiler* device_compiler() const noexcept = 0;
    };
} // namespace SushiSYCL::Compiler
