/**************************************************************************/
/* device_flag.hpp                                                        */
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
 * @file device_flag.hpp
 * @brief Declares the answer to a yes-or-no question about a device, whoever knows it.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/device_kind.hpp>
#include <SushiSYCL/device_info/device_query.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Returns whether @p device has what @p query asks for.
     *
     * The three aspects that name a kind follow from the device's kind. Graphs run on every device,
     * as the runtime gives the nodes one by one where the backend has no graphs of its own. A backend
     * answers every other question.
     */
    [[nodiscard]] inline Result<bool> ask_flag(const Device& device, DeviceQuery<bool> query)
    {
        const auto is_kind = [&device](DeviceKind wanted) -> Result<bool>
        {
            const Result<DeviceKind> kind = ask(device, K_DEVICE_KIND);
            return kind ? Result<bool>(kind.value() == wanted) : Result<bool>(kind.status());
        };
        if (query.name() == K_ASPECT_CPU.name())
        {
            return is_kind(DeviceKind::Cpu);
        }
        if (query.name() == K_ASPECT_GPU.name())
        {
            return is_kind(DeviceKind::Gpu);
        }
        if (query.name() == K_ASPECT_ACCELERATOR.name())
        {
            return is_kind(DeviceKind::Accelerator);
        }
        if (query.name() == K_ASPECT_GRAPH.name() || query.name() == K_ASPECT_LIMITED_GRAPH.name())
        {
            return true;
        }
        return ask(device, query);
    }
} // namespace SushiSYCL::Runtime
