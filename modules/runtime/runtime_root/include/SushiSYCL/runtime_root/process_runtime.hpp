/**************************************************************************/
/* process_runtime.hpp                                                    */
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
 * @file process_runtime.hpp
 * @brief Declares the one runtime of the process.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#pragma once

#include <SushiSYCL/runtime_root/runtime.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Returns the runtime of the process, which lives until the process ends.
     *
     * It takes the plugins beside the library that holds this function and the devices
     * `SY_DEVICE_FILTER` names. Everything below it receives what it needs through constructors, so
     * only the entry points of the public interface call this function.
     */
    [[nodiscard]] Runtime& process_runtime();
} // namespace SushiSYCL::Runtime
