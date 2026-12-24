/**************************************************************************/
/* device_filter.cpp                                                      */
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
 * @file device_filter.cpp
 * @brief Defines the reading of a device filter.
 * @author Mustafa Garip
 * @see modules/runtime/device_selection/README.md
 */

#include <SushiSYCL/device_selection/device_filter.hpp>

#include <algorithm>
#include <charconv>
#include <ranges>
#include <system_error>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "device_selection_log_category.hpp"

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Returns @p text without the spaces around it.
        std::string_view trimmed(std::string_view text)
        {
            const std::size_t first = text.find_first_not_of(' ');
            if (first == std::string_view::npos)
            {
                return {};
            }
            return text.substr(first, text.find_last_not_of(' ') - first + 1);
        }
    } // namespace

    DeviceFilter DeviceFilter::parse(std::string_view text)
    {
        DeviceFilter filter;
        if (trimmed(text).empty())
        {
            return filter;
        }
        filter.admits_all_ = false;
        for (const auto part : std::views::split(text, ','))
        {
            const std::string_view word = trimmed(std::string_view(part.begin(), part.end()));
            if (std::optional<Entry> entry = read_entry(word))
            {
                filter.entries_.push_back(std::move(*entry));
            }
            else
            {
                SY_LOG_WARN(
                    K_DEVICE_SELECTION_LOG_CATEGORY,
                    "cannot read '{}' in the device filter '{}'; it is left out. An entry is "
                    "a backend, such as host, or a backend and a number, such as cuda:0",
                    word, text);
            }
        }
        return filter;
    }

    bool DeviceFilter::admits_backend(std::string_view backend) const
    {
        return admits_all_ || std::ranges::any_of(entries_,
                                                  [backend](const Entry& entry)
                                                  {
                                                      return entry.backend == backend;
                                                  });
    }

    bool DeviceFilter::admits(std::string_view backend, std::uint32_t index) const
    {
        return admits_all_ || std::ranges::any_of(entries_,
                                                  [backend, index](const Entry& entry)
                                                  {
                                                      return entry.backend == backend &&
                                                             entry.index.value_or(index) == index;
                                                  });
    }

    std::optional<DeviceFilter::Entry> DeviceFilter::read_entry(std::string_view text)
    {
        const std::size_t colon = text.find(':');
        const std::string_view backend = text.substr(0, colon);
        if (backend.empty())
        {
            return std::nullopt;
        }
        if (colon == std::string_view::npos)
        {
            return Entry{std::string(backend), std::nullopt};
        }
        const std::string_view number = text.substr(colon + 1);
        std::uint32_t index = 0;
        const auto [end, error] =
            std::from_chars(number.data(), number.data() + number.size(), index);
        if (error != std::errc() || end != number.data() + number.size())
        {
            return std::nullopt;
        }
        return Entry{std::string(backend), index};
    }
} // namespace SushiSYCL::Runtime
