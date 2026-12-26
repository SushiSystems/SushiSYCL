/**************************************************************************/
/* process_runtime.cpp                                                    */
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
 * @file process_runtime.cpp
 * @brief Defines the one runtime of the process.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/process_runtime.hpp>

#include <memory>

#include <SushiSYCL/dynamic_library/library_location.hpp>
#include <SushiSYCL/plugin_loader/plugin_folder.hpp>
#include <SushiSYCL/runtime_root/logged_plugin_report.hpp>

#include "environment.hpp"

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Lives in the library whose folder holds the plugins.
        constexpr char K_ANCHOR = 0;

        /// @brief Builds the runtime and keeps its library loaded.
        Runtime* create_runtime()
        {
            pin_library_holding(&K_ANCHOR);
            return new Runtime(
                std::make_unique<PluginFolder>(library_holding(&K_ANCHOR).parent_path(),
                                               std::make_unique<LoggedPluginReport>()),
                read_variable("SY_DEVICE_FILTER"));
        }
    } // namespace

    Runtime& process_runtime()
    {
        // It is never deleted: at process exit the threads and drivers it uses may be gone.
        static Runtime* const runtime = create_runtime();
        return *runtime;
    }
} // namespace SushiSYCL::Runtime
