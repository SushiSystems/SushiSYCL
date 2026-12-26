/**************************************************************************/
/* nvptx_target.cpp                                                       */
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
 * @file nvptx_target.cpp
 * @brief Implements the names of the target.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#include <SushiSYCL/nvptx_target/nvptx_target.hpp>

#include <utility>

#include <SushiSYCL/driver/machine_devices.hpp>

#include "nvptx_architecture.hpp"

namespace SushiSYCL::Compiler
{
    NvptxTarget::NvptxTarget(std::string tools) : compiler_(std::move(tools))
    {
    }

    std::string_view NvptxTarget::spelling() const noexcept
    {
        return "nvidia_gpu_sm_<NN>, nvidia_gpu_sm_<NN>-generic";
    }

    bool NvptxTarget::claims(std::string_view name) const noexcept
    {
        return find_nvptx_architecture(name) != nullptr;
    }

    std::vector<std::string> NvptxTarget::portable_names() const
    {
        return {"nvidia_gpu_sm_75-generic"};
    }

    std::vector<std::string>
    NvptxTarget::names_on(const std::vector<MachineDevice>& devices) const
    {
        std::vector<std::string> names;
        for (const MachineDevice& device : devices)
        {
            std::string name = nvptx_target_for(device.architecture);
            if (!name.empty())
            {
                names.push_back(std::move(name));
            }
        }
        return names;
    }

    std::vector<std::string> NvptxTarget::host_pass_macros() const
    {
        return {};
    }

    const DeviceCompiler* NvptxTarget::device_compiler() const noexcept
    {
        return &compiler_;
    }
} // namespace SushiSYCL::Compiler
