/**************************************************************************/
/* shared_parts.hpp                                                       */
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
 * @file shared_parts.hpp
 * @brief Assembles the parts of a driver that need nothing of the vendor's own.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/cuda_interface/device_traits.hpp>
#include <SushiSYCL/cuda_interface/driver_cooperation.hpp>
#include <SushiSYCL/cuda_interface/driver_events.hpp>
#include <SushiSYCL/cuda_interface/driver_external_memory.hpp>
#include <SushiSYCL/cuda_interface/driver_external_semaphores.hpp>
#include <SushiSYCL/cuda_interface/driver_memory.hpp>
#include <SushiSYCL/cuda_interface/driver_ordered_memory.hpp>
#include <SushiSYCL/cuda_interface/driver_peers.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>

namespace SushiSYCL::CudaInterface
{
    /**
     * @brief Returns a driver with what @p device can do and both vendors' drivers do alike.
     *
     * The vendor adds its `DriverStreams`, `DriverModules` and `DriverGraphs`.
     */
    template <Vendor Type>
    [[nodiscard]] GpuBackend::GpuDriver
    shared_parts(const std::shared_ptr<const OpenDevice<Type>>& device)
    {
        using Attribute = typename Type::Attribute;
        const auto ask = [&](Attribute attribute)
        {
            return read_attribute<Type>(device->api(), attribute, device->number());
        };
        GpuBackend::GpuDriver driver;
        driver.events = std::make_unique<DriverEvents<Type>>(device);
        driver.memory = std::make_unique<DriverMemory<Type>>(device);
        if (ask(Attribute::HasMemoryPools) != 0)
        {
            driver.ordered_memory = std::make_unique<DriverOrderedMemory<Type>>(device);
        }
        if (ask(Attribute::LaunchesTogether) != 0)
        {
            driver.cooperation =
                std::make_unique<DriverCooperation<Type>>(device, ask(Attribute::ComputeUnits));
        }
        driver.external_memory = std::make_unique<DriverExternalMemory<Type>>(device);
        driver.external_semaphores = std::make_unique<DriverExternalSemaphores<Type>>(device);
        driver.peers = std::make_unique<DriverPeers<Type>>(device);
        return driver;
    }
} // namespace SushiSYCL::CudaInterface
