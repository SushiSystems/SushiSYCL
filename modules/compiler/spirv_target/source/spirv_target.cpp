/**************************************************************************/
/* spirv_target.cpp                                                       */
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
 * @file spirv_target.cpp
 * @brief Implements the names of the target.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#include <SushiSYCL/spirv_target/spirv_target.hpp>

#include <algorithm>

#include <SushiSYCL/driver/machine_devices.hpp>

namespace SushiSYCL::Compiler
{
    std::string_view SpirvTarget::spelling() const noexcept
    {
        return "spir64";
    }

    bool SpirvTarget::claims(std::string_view name) const noexcept
    {
        return name == spelling();
    }

    std::vector<std::string> SpirvTarget::portable_names() const
    {
        return {std::string(spelling())};
    }

    std::vector<std::string>
    SpirvTarget::names_on(const std::vector<MachineDevice>& devices) const
    {
        constexpr std::string_view K_BACKEND = "level_zero";
        const bool has_one = std::ranges::contains(devices, K_BACKEND, &MachineDevice::backend);
        return has_one ? portable_names() : std::vector<std::string>{};
    }

    std::vector<std::string> SpirvTarget::host_pass_macros() const
    {
        return {};
    }

    const DeviceCompiler* SpirvTarget::device_compiler() const noexcept
    {
        return &compiler_;
    }
} // namespace SushiSYCL::Compiler
