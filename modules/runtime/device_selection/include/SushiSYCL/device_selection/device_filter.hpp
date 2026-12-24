/**************************************************************************/
/* device_filter.hpp                                                      */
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
 * @file device_filter.hpp
 * @brief Declares which devices the program is allowed to see.
 * @author Mustafa Garip
 * @see modules/runtime/device_selection/README.md
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Admits the devices a list such as `cuda:0,host` names.
     *
     * An entry is a backend's name, for all its devices, or a name and the number of one device.
     */
    class DeviceFilter final
    {
        public:
            /// @brief Admits every device.
            DeviceFilter() = default;

            /**
             * @brief Reads @p text; an empty one admits every device.
             *
             * An entry that cannot be read is left out with one line in the log, so a list of such
             * entries alone admits no device.
             */
            [[nodiscard]] static DeviceFilter parse(std::string_view text);

            /// @brief Returns whether the program may see a device of the backend @p backend.
            [[nodiscard]] bool admits_backend(std::string_view backend) const;

            /// @brief Returns whether the program sees device @p index of the backend @p backend.
            [[nodiscard]] bool admits(std::string_view backend, std::uint32_t index) const;

        private:
            /// @brief Holds one entry of the list.
            struct Entry
            {
                    std::string backend;                /**< Names the backend. */
                    std::optional<std::uint32_t> index; /**< Names one device; empty for all. */
            };

            /// @brief Returns the entry @p text spells, or nothing when it cannot be read.
            [[nodiscard]] static std::optional<Entry> read_entry(std::string_view text);

            bool admits_all_ = true;
            std::vector<Entry> entries_;
    };
} // namespace SushiSYCL::Runtime
