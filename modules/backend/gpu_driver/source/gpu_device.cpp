/**************************************************************************/
/* gpu_device.cpp                                                         */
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
 * @file gpu_device.cpp
 * @brief Opens a GPU as a context.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <new>
#include <utility>

#include "gpu_context.hpp"

namespace SushiSYCL::GpuBackend
{
    GpuDevice::GpuDevice(Runtime::DeviceFacts facts, DriverOpener open, LiveAnswers live_answers)
        : facts_(std::move(facts)), open_(std::move(open)), live_answers_(std::move(live_answers))
    {
    }

    std::optional<Runtime::DeviceValue> GpuDevice::query(std::string_view name) const
    {
        const auto live = live_answers_.find(name);
        return live == live_answers_.end() ? facts_.find(name) : live->second();
    }

    Result<std::unique_ptr<Runtime::Context>> GpuDevice::open_context()
    {
        try
        {
            Result<std::unique_ptr<GpuDriver>> driver = open_();
            if (!driver)
            {
                return driver.status();
            }
            return std::unique_ptr<Runtime::Context>(
                std::make_unique<GpuContext>(std::move(driver).value()));
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }
} // namespace SushiSYCL::GpuBackend
