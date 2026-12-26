/**************************************************************************/
/* logged_plugin_report.cpp                                               */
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
 * @file logged_plugin_report.cpp
 * @brief Implements the report of the runtime's plugins that goes to the log.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/logged_plugin_report.hpp>

#include <SushiSYCL/logging/log.hpp>

#include "runtime_root_log_category.hpp"

namespace SushiSYCL::Runtime
{
    void LoggedPluginReport::loaded(std::string_view backend, std::string_view file)
    {
        SY_LOG_INFO(K_RUNTIME_ROOT_LOG_CATEGORY, "loaded the backend {} from {}", backend, file);
    }

    void LoggedPluginReport::left_out(std::string_view reason)
    {
        SY_LOG_WARN(K_RUNTIME_ROOT_LOG_CATEGORY, "{}", reason);
    }
} // namespace SushiSYCL::Runtime
