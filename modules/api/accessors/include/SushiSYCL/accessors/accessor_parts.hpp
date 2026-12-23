/**************************************************************************/
/* accessor_parts.hpp                                                     */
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
 * @file accessor_parts.hpp
 * @brief Reads what an accessor is made of.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/accessors/accessor.hpp>
#include <SushiSYCL/buffers/access_kind.hpp>
#include <SushiSYCL/buffers/access_list.hpp>
#include <SushiSYCL/buffers/buffer_part.hpp>

namespace SushiSYCL::Api
{
    /// @brief Reads the parts of an accessor SYCL has no function for.
    struct AccessorParts
    {
            /// @brief Adds the access of @p accessor to @p group, if it is a placeholder.
            template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
                      sycl::access::placeholder Holder>
            static void
            require(AccessList& group,
                    const sycl::accessor<Data, Dimensions, Mode, Target, Holder>& accessor)
            {
                if (accessor.stand_in_ != nullptr)
                {
                    const StandIn& stand_in = *accessor.stand_in_;
                    group.add(stand_in, access_kind<Mode, Target>(stand_in.discards));
                }
            }

            /// @brief Returns where the command of @p group finds the first element of the buffer of
            /// @p accessor.
            template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
                      sycl::access::placeholder Holder>
            [[nodiscard]] static std::remove_const_t<Data>*
            data_in(const AccessList& group,
                    const sycl::accessor<Data, Dimensions, Mode, Target, Holder>& accessor)
            {
                using Value = std::remove_const_t<Data>;
                return accessor.stand_in_ == nullptr
                           ? const_cast<Value*>(accessor.data())
                           : static_cast<Value*>(group.address_of(*accessor.stand_in_));
            }

            /// @brief Returns where the command of @p group finds the first element of @p accessor.
            template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
                      sycl::access::placeholder Holder>
            [[nodiscard]] static std::remove_const_t<Data>*
            first_in(const AccessList& group,
                     const sycl::accessor<Data, Dimensions, Mode, Target, Holder>& accessor)
            {
                return data_in(group, accessor) + accessor.first();
            }

            /// @brief Returns how many elements each dimension of the buffer of @p accessor has.
            template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
                      sycl::access::placeholder Holder>
            [[nodiscard]] static const auto& extent_of(
                const sycl::accessor<Data, Dimensions, Mode, Target, Holder>& accessor) noexcept
            {
                return accessor.extent();
            }

            /// @brief Returns how many elements each dimension of @p accessor has.
            template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
                      sycl::access::placeholder Holder>
            [[nodiscard]] static const auto& shape_of(
                const sycl::accessor<Data, Dimensions, Mode, Target, Holder>& accessor) noexcept
            {
                return accessor.shape();
            }
    };

    /// @brief Is true for a `sycl::accessor`.
    template <typename Candidate>
    inline constexpr bool is_accessor_v = false;

    /// @brief Is the case of an accessor.
    template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
              sycl::access::placeholder Holder>
    inline constexpr bool is_accessor_v<sycl::accessor<Data, Dimensions, Mode, Target, Holder>> =
        true;
} // namespace SushiSYCL::Api
