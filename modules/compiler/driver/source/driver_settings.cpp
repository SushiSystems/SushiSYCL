/**************************************************************************/
/* driver_settings.cpp                                                    */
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
 * @file driver_settings.cpp
 * @brief Implements the reader of the driver's settings.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/driver_settings.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_FORMAT_VERSION = "1";

        /// @brief Holds one setting under its key in the file and its variable.
        struct Setting
        {
                std::string_view key;                /**< The key in the file. */
                const char* variable;                /**< The variable that comes first. */
                std::string DriverSettings::* value; /**< Where the setting is held. */
        };

        /// @brief Lists every setting.
        constexpr std::array<Setting, 4> K_SETTINGS{{
            {"front_end", "SY_FRONT_END", &DriverSettings::front_end},
            {"nvidia_tools", "SY_NVIDIA_TOOLS", &DriverSettings::nvidia_tools},
            {"amd_tools", "SY_AMD_TOOLS", &DriverSettings::amd_tools},
            {"plugins", "SY_PLUGINS", &DriverSettings::plugins},
        }};

        /// @brief Returns @p text without the spaces at its ends.
        std::string_view trimmed(std::string_view text)
        {
            constexpr std::string_view K_SPACES = " \t\r";
            const std::size_t first = text.find_first_not_of(K_SPACES);
            if (first == std::string_view::npos)
            {
                return {};
            }
            return text.substr(first, text.find_last_not_of(K_SPACES) - first + 1);
        }

        /// @brief Returns the refusal of the line numbered @p number.
        ReadSettings refuse_line(std::size_t number, std::string_view reason)
        {
            return {{},
                    "sushisycl.toml, line " + std::to_string(number) + ": " + std::string(reason)};
        }
    } // namespace

    ReadSettings read_driver_settings(std::string_view text)
    {
        ReadSettings read;
        bool has_version = false;
        for (std::size_t number = 1; !text.empty(); ++number)
        {
            const std::size_t end = text.find('\n');
            const std::string_view line = trimmed(text.substr(0, end));
            text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
            if (line.empty() || line.front() == '#')
            {
                continue;
            }
            const std::size_t equals = line.find('=');
            const std::string_view key = trimmed(line.substr(0, equals));
            const std::string_view value = equals == std::string_view::npos
                                               ? std::string_view{}
                                               : trimmed(line.substr(equals + 1));
            if (key == "format_version")
            {
                if (value != K_FORMAT_VERSION)
                {
                    return refuse_line(number, "format version " + std::string(value) +
                                                   " is not 1, the one this driver reads");
                }
                has_version = true;
                continue;
            }
            const auto setting = std::ranges::find(K_SETTINGS, key, &Setting::key);
            if (setting == K_SETTINGS.end())
            {
                return refuse_line(number, "unknown setting '" + std::string(key) + "'");
            }
            // The writer puts paths in single quotes, which TOML reads without escapes.
            if (value.size() < 2 || value.front() != '\'' || value.back() != '\'')
            {
                return refuse_line(number, "a path stands in single quotes");
            }
            read.settings.*(setting->value) = value.substr(1, value.size() - 2);
        }
        if (!has_version)
        {
            return {{}, "sushisycl.toml names no format_version"};
        }
        return read;
    }

    DriverSettings with_variables(DriverSettings settings, const VariableReader& read_variable)
    {
        for (const Setting& setting : K_SETTINGS)
        {
            std::string value = read_variable(setting.variable);
            if (!value.empty())
            {
                settings.*(setting.value) = std::move(value);
            }
        }
        return settings;
    }
} // namespace SushiSYCL::Compiler
