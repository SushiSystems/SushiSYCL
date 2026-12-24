/**************************************************************************/
/* level_zero_log_category.hpp                                            */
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
 * @file level_zero_log_category.hpp
 * @brief Declares the log category of the Level Zero backend.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <SushiSYCL/logging/sushisycl_log_project.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Names the Level Zero backend in its records.
    inline constexpr SushiLog::LogCategory K_LEVEL_ZERO_LOG_CATEGORY =
        SushiLog::make_log_category(K_SUSHISYCL_LOG_PROJECT, "level_zero");
} // namespace SushiSYCL::LevelZeroBackend
