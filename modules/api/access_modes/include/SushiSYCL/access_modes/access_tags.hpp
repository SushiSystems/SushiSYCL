/**************************************************************************/
/* access_tags.hpp                                                        */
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
 * @file access_tags.hpp
 * @brief Defines the tags that let an accessor find its template arguments.
 * @author Mustafa Garip
 * @see modules/api/access_modes/README.md
 */

#pragma once

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>

namespace SushiSYCL::Api
{
    /// @brief Gives an accessor its mode and its target.
    template <sycl::access_mode Mode, sycl::target Target>
    struct AccessTag
    {
            static constexpr sycl::access_mode K_MODE = Mode;
            static constexpr sycl::target K_TARGET = Target;
    };

    /// @brief Is true for an `AccessTag`.
    template <typename Candidate>
    inline constexpr bool is_access_tag_v = false;

    /// @brief Is the case of a tag.
    template <sycl::access_mode Mode, sycl::target Target>
    inline constexpr bool is_access_tag_v<AccessTag<Mode, Target>> = true;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Makes an accessor that reads on the device.
        inline constexpr SushiSYCL::Api::AccessTag<access_mode::read, target::device> read_only{};

        /// @brief Makes an accessor that writes on the device.
        inline constexpr SushiSYCL::Api::AccessTag<access_mode::write, target::device> write_only{};

        /// @brief Makes an accessor that reads and writes on the device.
        inline constexpr SushiSYCL::Api::AccessTag<access_mode::read_write, target::device>
            read_write{};

        /// @brief Makes an accessor that reads in a host task.
        inline constexpr SushiSYCL::Api::AccessTag<access_mode::read, target::host_task>
            read_only_host_task{};

        /// @brief Makes an accessor that writes in a host task.
        inline constexpr SushiSYCL::Api::AccessTag<access_mode::write, target::host_task>
            write_only_host_task{};

        /// @brief Makes an accessor that reads and writes in a host task.
        inline constexpr SushiSYCL::Api::AccessTag<access_mode::read_write, target::host_task>
            read_write_host_task{};
    } // namespace sushisycl_v0
} // namespace sycl
