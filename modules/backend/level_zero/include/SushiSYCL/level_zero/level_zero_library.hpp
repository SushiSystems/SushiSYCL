/**************************************************************************/
/* level_zero_library.hpp                                                 */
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
 * @file level_zero_library.hpp
 * @brief Declares what loads the Level Zero loader of Intel's driver.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <functional>
#include <memory>
#include <string>

#include <SushiSYCL/level_zero/driver_api.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Holds the functions of Level Zero, or why there are none.
    struct LoadedLevelZeroApi
    {
            std::shared_ptr<const LevelZeroApi> api; /**< Keeps the loader loaded; null without. */
            std::string problem;                     /**< Says why there is none. */
    };

    /// @brief Finds Level Zero.
    using LevelZeroApiLoader = std::function<LoadedLevelZeroApi()>;

    /// @brief Loads the Level Zero loader of this machine.
    [[nodiscard]] LoadedLevelZeroApi load_level_zero_api();
} // namespace SushiSYCL::LevelZeroBackend
