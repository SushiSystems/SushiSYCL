/**************************************************************************/
/* default_device.cpp                                                     */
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
 * @file default_device.cpp
 * @brief Defines the order in which kinds of devices are preferred.
 * @author Mustafa Garip
 * @see modules/runtime/device_selection/README.md
 */

#include <SushiSYCL/device_selection/default_device.hpp>

#include <algorithm>

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Returns the rank of @p kind; the highest is preferred.
        int rank_of(DeviceKind kind)
        {
            switch (kind)
            {
                case DeviceKind::Cpu: return 0;
                case DeviceKind::Accelerator: return 1;
                case DeviceKind::Gpu: return 2;
            }
            return -1;
        }
    } // namespace

    std::optional<std::size_t> default_device(std::span<const DeviceKind> kinds)
    {
        if (kinds.empty())
        {
            return std::nullopt;
        }
        const auto best = std::ranges::max_element(kinds, {}, rank_of);
        return static_cast<std::size_t>(best - kinds.begin());
    }
} // namespace SushiSYCL::Runtime
