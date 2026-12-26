/**************************************************************************/
/* printed_plugin_report.cpp                                              */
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
 * @file printed_plugin_report.cpp
 * @brief Implements the report of plugins that `sushisycl++` prints.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#include "printed_plugin_report.hpp"

#include <ostream>

namespace SushiSYCL::Compiler
{
    PrintedPluginReport::PrintedPluginReport(std::ostream& notes) : notes_(notes)
    {
    }

    void PrintedPluginReport::loaded(std::string_view /*backend*/, std::string_view /*file*/)
    {
    }

    void PrintedPluginReport::left_out(std::string_view reason)
    {
        notes_ << "sushisycl++: note: " << reason << '\n';
    }
} // namespace SushiSYCL::Compiler
