/**************************************************************************/
/* hip_library.hpp                                                        */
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
 * @file hip_library.hpp
 * @brief Declares what loads HIP.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <functional>

#include <SushiSYCL/dynamic_library/loaded_functions.hpp>
#include <SushiSYCL/hip/driver_api.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Holds the functions of HIP, or why there are none.
    using LoadedHipApi = LoadedFunctions<HipApi>;

    /// @brief Finds HIP.
    using HipApiLoader = std::function<LoadedHipApi()>;

    /// @brief Loads the newest HIP of this machine whose interface is known: 7, then 6.
    [[nodiscard]] LoadedHipApi load_hip_api();
} // namespace SushiSYCL::HipBackend
