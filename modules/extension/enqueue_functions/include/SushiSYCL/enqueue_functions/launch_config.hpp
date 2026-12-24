/**************************************************************************/
/* launch_config.hpp                                                      */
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
 * @file launch_config.hpp
 * @brief Declares launch_config, a range and the properties of one launch.
 * @author Mustafa Garip
 * @see modules/extension/enqueue_functions/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/property_lists/properties.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Is true for a range of the program, which a launch can span.
    template <typename Candidate>
    inline constexpr bool is_launch_range_v = false;

    /// @brief Is the case of a range without work-groups.
    template <int Dimensions>
    inline constexpr bool is_launch_range_v<sycl::range<Dimensions>> = true;

    /// @brief Is the case of a range with work-groups.
    template <int Dimensions>
    inline constexpr bool is_launch_range_v<sycl::nd_range<Dimensions>> = true;
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /**
             * @brief Holds the range and the properties of one launch.
             *
             * No property of SushiSYCL speaks of a launch, so the list is empty.
             */
            template <typename Range, typename Properties = empty_properties_t,
                      typename = std::enable_if_t<SushiSYCL::Extension::is_launch_range_v<Range> &&
                                                  is_property_list_v<Properties>>>
            class launch_config
            {
                public:
                    static_assert(std::is_same_v<Properties, empty_properties_t>,
                                  "No property describes a launch; a kernel states its own with "
                                  "get(properties_tag).");

                    /// @brief Spans @p range.
                    launch_config(Range range, Properties = {}) noexcept : range_(range)
                    {
                    }

                    /// @brief Returns the range; the functions that launch call it.
                    [[nodiscard]] const Range& launch_range() const noexcept
                    {
                        return range_;
                    }

                private:
                    Range range_;
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
