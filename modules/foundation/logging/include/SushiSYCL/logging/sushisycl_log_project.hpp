/**************************************************************************/
/* sushisycl_log_project.hpp                                              */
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
 * @file sushisycl_log_project.hpp
 * @brief Declares the SushiLog project of SushiSYCL.
 * @author Mustafa Garip
 * @see modules/foundation/logging/README.md
 */

#pragma once

#include <SushiLog/log/log_category.hpp>

namespace SushiSYCL
{
    /// @brief Names SushiSYCL in every record; `SY_LOG_LEVEL` sets its level.
    inline constexpr SushiLog::LogProject K_SUSHISYCL_LOG_PROJECT{"sushisycl", "SY_LOG_LEVEL"};
} // namespace SushiSYCL
