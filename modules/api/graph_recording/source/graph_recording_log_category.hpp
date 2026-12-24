/**************************************************************************/
/* graph_recording_log_category.hpp                                       */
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
 * @file graph_recording_log_category.hpp
 * @brief Names the category graph_recording logs under.
 * @author Mustafa Garip
 * @see modules/api/graph_recording/README.md
 */

#pragma once

#include <SushiSYCL/logging/sushisycl_log_project.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names graph_recording in its records.
    inline constexpr SushiLog::LogCategory K_GRAPH_RECORDING_LOG_CATEGORY =
        SushiLog::make_log_category(K_SUSHISYCL_LOG_PROJECT, "graph_recording");
} // namespace SushiSYCL::Api
