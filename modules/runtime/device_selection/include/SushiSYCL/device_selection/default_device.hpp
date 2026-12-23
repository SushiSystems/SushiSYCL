/**************************************************************************/
/* default_device.hpp                                                     */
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
 * @file default_device.hpp
 * @brief Declares which device a program gets when it names none.
 * @author Mustafa Garip
 * @see modules/runtime/device_selection/README.md
 */

#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include <SushiSYCL/device_info/device_kind.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Returns the position of the default device among @p kinds, or nothing among none.
     *
     * A GPU comes before an accelerator and an accelerator before the CPU; the first of equals wins.
     */
    [[nodiscard]] std::optional<std::size_t> default_device(std::span<const DeviceKind> kinds);
} // namespace SushiSYCL::Runtime
