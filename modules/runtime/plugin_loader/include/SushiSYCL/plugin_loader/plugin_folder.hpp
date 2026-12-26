/**************************************************************************/
/* plugin_folder.hpp                                                      */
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
 * @file plugin_folder.hpp
 * @brief Declares the backends in the shared libraries of one folder.
 * @author Mustafa Garip
 * @see modules/runtime/plugin_loader/README.md
 */

#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/plugin_loader/backend_source.hpp>
#include <SushiSYCL/plugin_loader/plugin_report.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Loads every library of a folder that is named as a plugin.
     *
     * A plugin that cannot be used is left out with one line in the report. Once its entry point
     * ran, a plugin stays loaded until the process ends, and so does every library it needs.
     */
    class PluginFolder final : public BackendSource
    {
        public:
            /// @brief Takes the plugins of @p folder, an absolute path, and tells @p report of them.
            PluginFolder(std::filesystem::path folder, std::unique_ptr<PluginReport> report);

            /// @brief Loads the plugins in the order of their file names.
            [[nodiscard]] std::vector<std::unique_ptr<Backend>> load() override;

        private:
            std::filesystem::path folder_;
            std::unique_ptr<PluginReport> report_;
    };
} // namespace SushiSYCL::Runtime
