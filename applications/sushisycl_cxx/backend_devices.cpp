/**************************************************************************/
/* backend_devices.cpp                                                    */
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
 * @file backend_devices.cpp
 * @brief Implements the devices of the machine as the backends of the runtime find them.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#include "backend_devices.hpp"

#include <cstdint>
#include <memory>
#include <string>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/plugin_loader/loaded_backend.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Compiler
{
    BackendDevices::BackendDevices(Runtime::BackendSource& source) : source_(source)
    {
    }

    std::vector<MachineDevice> BackendDevices::list()
    {
        std::vector<MachineDevice> devices;
        for (const Runtime::LoadedBackend& loaded : source_.load())
        {
            Runtime::Backend& backend = loaded.backend();
            for (const Runtime::Platform& platform : backend.find_platforms())
            {
                for (const std::unique_ptr<Runtime::Device>& device : platform.devices)
                {
                    const Result<std::uint64_t> architecture =
                        Runtime::ask(*device, Runtime::K_DEVICE_ARCHITECTURE);
                    devices.push_back(
                        {std::string(backend.name()), architecture ? architecture.value() : 0});
                }
            }
        }
        return devices;
    }
} // namespace SushiSYCL::Compiler
