/**************************************************************************/
/* plugin_report.hpp                                                      */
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
 * @file plugin_report.hpp
 * @brief Declares who hears what became of each plugin.
 * @author Mustafa Garip
 * @see modules/runtime/plugin_loader/README.md
 */

#pragma once

#include <string_view>

namespace SushiSYCL::Runtime
{
    /// @brief Hears which plugins were loaded and why others were left out.
    class PluginReport
    {
        public:
            virtual ~PluginReport() = default;

            /// @brief Takes the name of a loaded backend and the file it came from.
            virtual void loaded(std::string_view backend, std::string_view file) = 0;

            /// @brief Takes one line that names a plugin or a folder and says why it is left out.
            virtual void left_out(std::string_view reason) = 0;
    };
} // namespace SushiSYCL::Runtime
