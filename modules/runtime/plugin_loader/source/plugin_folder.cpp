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
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <SushiSYCL/backend_interface/plugin_entry.hpp>
#include <SushiSYCL/dynamic_library/dynamic_library.hpp>
#include <SushiSYCL/dynamic_library/library_location.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "plugin_loader_log_category.hpp"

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
        std::vector<std::filesystem::path> plugins_in(const std::filesystem::path& folder)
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
                SY_LOG_WARN(K_PLUGIN_LOADER_LOG_CATEGORY,
                            "cannot read the plugin folder {}: {}; going on with {} plugins",
                            text_of(folder), error.message(), files.size());
            }
            std::ranges::sort(files);
            return files;
        }

        /// @brief Returns the backend of the plugin @p file, or nothing after one line in the log.
        std::optional<LoadedBackend> load_plugin(const std::filesystem::path& file)
        {
            OpenedLibrary opened = DynamicLibrary::open(file);
            if (!opened.library)
            {
                SY_LOG_WARN(K_PLUGIN_LOADER_LOG_CATEGORY, "cannot load the plugin {}: {}; left out",
                            text_of(file), opened.problem);
                return std::nullopt;
            }
            const auto entry =
                reinterpret_cast<PluginEntry>(opened.library->symbol(K_PLUGIN_ENTRY_NAME));
            if (entry == nullptr)
            {
                SY_LOG_WARN(K_PLUGIN_LOADER_LOG_CATEGORY, "{} exports no {}; left out",
                            text_of(file), K_PLUGIN_ENTRY_NAME);
                return std::nullopt;
            }
            Backend* given = nullptr;
            const std::uint32_t version = entry(K_PLUGIN_ABI_VERSION, &given);
            std::unique_ptr<Backend> backend(given);
            if (version != K_PLUGIN_ABI_VERSION)
            {
                SY_LOG_WARN(K_PLUGIN_LOADER_LOG_CATEGORY,
                            "the plugin {} is built for ABI version {} and the runtime for {}; "
                            "left out",
                            text_of(file), version, K_PLUGIN_ABI_VERSION);
                return std::nullopt;
            }
            if (backend == nullptr)
            {
                SY_LOG_WARN(K_PLUGIN_LOADER_LOG_CATEGORY, "the plugin {} gave no backend; left out",
                            text_of(file));
                return std::nullopt;
            }
            SY_LOG_INFO(K_PLUGIN_LOADER_LOG_CATEGORY, "loaded the backend {} from {}",
                        backend->name(), text_of(file));
            return LoadedBackend(std::move(*opened.library), std::move(backend));
        }
    } // namespace

    PluginFolder::PluginFolder(std::filesystem::path folder) : folder_(std::move(folder))
    {
    }

    std::vector<LoadedBackend> PluginFolder::load()
    {
        std::vector<LoadedBackend> backends;
        for (const std::filesystem::path& file : plugins_in(folder_))
        {
            if (std::optional<LoadedBackend> backend = load_plugin(file))
            {
                backends.push_back(std::move(*backend));
            }
        }
        return backends;
    }
} // namespace SushiSYCL::Runtime
