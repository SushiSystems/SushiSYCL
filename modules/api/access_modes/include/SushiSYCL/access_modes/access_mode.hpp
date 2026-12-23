/**************************************************************************/
/* access_mode.hpp                                                        */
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
 * @file access_mode.hpp
 * @brief Says whether an accessor reads, writes or does both.
 * @author Mustafa Garip
 * @see modules/api/access_modes/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Says what a command or the host does with the data of an accessor.
        enum class access_mode
        {
            read = 1024, /**< It reads. */
            write,       /**< It writes, and what it does not write stays. */
            read_write,  /**< It does both. */
        };

        namespace access
        {
            /// @brief Is the name of SYCL 1.2.1.
            using mode = access_mode;
        } // namespace access
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Says whether an accessor of the mode @p Mode writes.
    template <sycl::access_mode Mode>
    inline constexpr bool is_writing_mode_v = Mode != sycl::access_mode::read;

    /// @brief Says whether an accessor of the mode @p Mode reads.
    template <sycl::access_mode Mode>
    inline constexpr bool is_reading_mode_v = Mode != sycl::access_mode::write;
} // namespace SushiSYCL::Api
