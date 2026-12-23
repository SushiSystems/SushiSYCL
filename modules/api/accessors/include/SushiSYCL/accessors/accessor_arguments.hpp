/**************************************************************************/
/* accessor_arguments.hpp                                                 */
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
 * @file accessor_arguments.hpp
 * @brief Checks and completes the arguments of an accessor.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/no_init.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says whether an accessor may be made for elements of the type @p Data with the mode
    /// @p Mode.
    template <typename Data, sycl::access_mode Mode>
    inline constexpr bool is_access_allowed_v = !std::is_const_v<Data> || !is_writing_mode_v<Mode>;

    /**
     * @brief Returns whether an accessor needs nothing the buffer held before.
     *
     * It needs what it leaves out, so it discards only when it reaches the whole buffer.
     * @throws sycl::exception with `errc::invalid` for elements outside the buffer, and for
     *         `no_init` with an accessor that reads only.
     */
    template <sycl::access_mode Mode, int Dimensions>
    [[nodiscard]] bool
    discards_data(const sycl::range<Dimensions>& extent, const sycl::range<Dimensions>& shape,
                  const sycl::id<Dimensions>& offset, const sycl::property_list& properties)
    {
        for (int dimension = 0; dimension < Dimensions; ++dimension)
        {
            if (offset[dimension] > extent[dimension] ||
                shape[dimension] > extent[dimension] - offset[dimension])
            {
                throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                      "an accessor reaches elements outside its buffer");
            }
        }
        const bool discards = properties.has_property<sycl::property::no_init>();
        if (discards && !is_writing_mode_v<Mode>)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "an accessor that reads only needs the data no_init leaves out");
        }
        return discards && shape == extent;
    }
} // namespace SushiSYCL::Api
