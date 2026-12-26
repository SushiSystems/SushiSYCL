/**************************************************************************/
/* printed_plugin_report.hpp                                              */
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
 * @file printed_plugin_report.hpp
 * @brief Declares the report of plugins that `sushisycl++` prints.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#pragma once

#include <iosfwd>
#include <string_view>

#include <SushiSYCL/plugin_loader/plugin_report.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Prints a note for each plugin that is left out.
    class PrintedPluginReport final : public Runtime::PluginReport
    {
        public:
            /// @brief Writes to @p notes, which outlives the report.
            explicit PrintedPluginReport(std::ostream& notes);

            /// @brief Prints nothing, since a user of a compiler asked for no list of plugins.
            void loaded(std::string_view backend, std::string_view file) override;

            void left_out(std::string_view reason) override;

        private:
            std::ostream& notes_;
    };
} // namespace SushiSYCL::Compiler
