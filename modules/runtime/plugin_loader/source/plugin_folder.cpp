/**************************************************************************/
/* plugin_folder.cpp                                                      */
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
 * @file plugin_folder.cpp
 * @brief Defines the loading of a folder's plugins.
 * @author Mustafa Garip
 * @see modules/runtime/plugin_loader/README.md
 */

#include <SushiSYCL/plugin_loader/plugin_folder.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <SushiSYCL/backend_interface/plugin_entry.hpp>
#include <SushiSYCL/dynamic_library/dynamic_library.hpp>
#include <SushiSYCL/dynamic_library/library_location.hpp>

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Stands for the backend's name in the pattern of a plugin's file name.
        constexpr std::string_view K_ANY_NAME = "*";

        /// @brief Returns @p path as UTF-8 text with forward slashes.
        std::string text_of(const std::filesystem::path& path)
        {
            const std::u8string text = path.generic_u8string();
            return {text.begin(), text.end()};
        }

        /// @brief Returns whether @p file is named as a plugin of this system.
        bool is_plugin_name(const std::filesystem::path& file)
        {
            const std::string pattern =
                library_file_name("sushisycl_backend_" + std::string(K_ANY_NAME));
            const std::size_t star = pattern.find(K_ANY_NAME);
            const std::string_view before = std::string_view(pattern).substr(0, star);
            const std::string_view after = std::string_view(pattern).substr(star + 1);
            const std::string name = text_of(file.filename());
            return name.size() > before.size() + after.size() && name.starts_with(before) &&
                   name.ends_with(after);
        }

        /// @brief Returns the plugins of @p folder in the order of their names.
        std::vector<std::filesystem::path> plugins_in(const std::filesystem::path& folder,
                                                      PluginReport& report)
        {
            std::vector<std::filesystem::path> files;
            std::error_code error;
            std::filesystem::directory_iterator entry(folder, error);
            for (; !error && entry != std::filesystem::directory_iterator(); entry.increment(error))
            {
                if (is_plugin_name(entry->path()))
                {
                    files.push_back(entry->path());
                }
            }
            if (error)
            {
                report.left_out("cannot read the plugin folder " + text_of(folder) + ": " +
                                error.message() + "; going on with " +
                                std::to_string(files.size()) + " plugins");
            }
            std::ranges::sort(files);
            return files;
        }

        /// @brief Returns the backend of the plugin @p file, or null after one line in @p report.
        std::unique_ptr<Backend> load_plugin(const std::filesystem::path& file,
                                             PluginReport& report)
        {
            const std::string name = text_of(file);
            OpenedLibrary opened = DynamicLibrary::open(file);
            if (!opened.library)
            {
                report.left_out("cannot load the plugin " + name + ": " + opened.problem +
                                "; left out");
                return nullptr;
            }
            const auto entry =
                reinterpret_cast<PluginEntry>(opened.library->symbol(K_PLUGIN_ENTRY_NAME));
            if (entry == nullptr)
            {
                report.left_out(name + " exports no " + K_PLUGIN_ENTRY_NAME + "; left out");
                return nullptr;
            }
            // A driver or a logger the plugin uses may hold memory and threads for good.
            std::move(*opened.library).keep_loaded();
            Backend* given = nullptr;
            const std::uint32_t version = entry(K_PLUGIN_ABI_VERSION, &given);
            std::unique_ptr<Backend> backend(given);
            if (version != K_PLUGIN_ABI_VERSION)
            {
                report.left_out("the plugin " + name + " is built for ABI version " +
                                std::to_string(version) + " and this program for " +
                                std::to_string(K_PLUGIN_ABI_VERSION) + "; left out");
                return nullptr;
            }
            if (backend == nullptr)
            {
                report.left_out("the plugin " + name + " gave no backend; left out");
                return nullptr;
            }
            report.loaded(backend->name(), name);
            return backend;
        }
    } // namespace

    PluginFolder::PluginFolder(std::filesystem::path folder, std::unique_ptr<PluginReport> report)
        : folder_(std::move(folder)), report_(std::move(report))
    {
    }

    std::vector<std::unique_ptr<Backend>> PluginFolder::load()
    {
        std::vector<std::unique_ptr<Backend>> backends;
        for (const std::filesystem::path& file : plugins_in(folder_, *report_))
        {
            if (std::unique_ptr<Backend> backend = load_plugin(file, *report_))
            {
                backends.push_back(std::move(backend));
            }
        }
        return backends;
    }
} // namespace SushiSYCL::Runtime
