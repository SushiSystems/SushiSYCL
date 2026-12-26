/**************************************************************************/
/* logged_plugin_report.hpp                                               */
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
 * @file logged_plugin_report.hpp
 * @brief Declares the report of the runtime's plugins that goes to the log.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/plugin_loader/plugin_report.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Writes a line per plugin to the log.
    class LoggedPluginReport final : public PluginReport
    {
        public:
            /// @brief Writes one `INFO` line.
            void loaded(std::string_view backend, std::string_view file) override;

            /// @brief Writes one `WARN` line.
            void left_out(std::string_view reason) override;
    };
} // namespace SushiSYCL::Runtime
