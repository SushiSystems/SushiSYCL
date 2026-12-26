/**************************************************************************/
/* amdgcn_target.cpp                                                      */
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
 * @file amdgcn_target.cpp
 * @brief Implements the names of the target.
 * @author Mustafa Garip
 * @see modules/compiler/amdgcn_target/README.md
 */

#include <SushiSYCL/amdgcn_target/amdgcn_target.hpp>

#include <utility>

#include <SushiSYCL/driver/machine_devices.hpp>

#include "amdgcn_architecture.hpp"

namespace SushiSYCL::Compiler
{
    AmdgcnTarget::AmdgcnTarget(std::string tools) : compiler_(std::move(tools))
    {
    }

    std::string_view AmdgcnTarget::spelling() const noexcept
    {
        return "amd_gpu_gfx<NNNN>, amd_gpu_gfx<N>-generic";
    }

    bool AmdgcnTarget::claims(std::string_view name) const noexcept
    {
        return !amdgcn_architecture(name).empty();
    }

    std::vector<std::string> AmdgcnTarget::portable_names() const
    {
        return generic_amdgcn_targets();
    }

    std::vector<std::string>
    AmdgcnTarget::names_on(const std::vector<MachineDevice>& devices) const
    {
        std::vector<std::string> names;
        for (const MachineDevice& device : devices)
        {
            std::string name = amdgcn_target_for(device.architecture);
            if (!name.empty())
            {
                names.push_back(std::move(name));
            }
        }
        return names;
    }

    std::vector<std::string> AmdgcnTarget::host_pass_macros() const
    {
        return {};
    }

    const DeviceCompiler* AmdgcnTarget::device_compiler() const noexcept
    {
        return &compiler_;
    }
} // namespace SushiSYCL::Compiler
