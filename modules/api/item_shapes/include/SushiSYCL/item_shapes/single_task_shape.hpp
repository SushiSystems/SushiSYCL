/**************************************************************************/
/* single_task_shape.hpp                                                  */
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
 * @file single_task_shape.hpp
 * @brief Declares the shape of a launch that runs its kernel once.
 * @author Mustafa Garip
 * @see modules/api/item_shapes/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/call_kernel.hpp>
#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/work_size.hpp>

namespace SushiSYCL::Api
{
    /// @brief Calls a kernel without an argument, once.
    struct SingleTaskShape
    {
            /// @brief Returns one work-item.
            [[nodiscard]] constexpr WorkSize global_size() const noexcept
            {
                return {};
            }

            /// @brief Returns zeros, since there is no group.
            [[nodiscard]] constexpr WorkSize local_size() const noexcept
            {
                return WorkSize{{0, 0, 0}};
            }

            /// @brief Returns 1.
            [[nodiscard]] constexpr std::uint64_t item_count() const noexcept
            {
                return 1;
            }

            /// @brief Returns zeros, the indices of the one work-item.
            [[nodiscard]] constexpr ItemIndices indices_of(std::uint64_t /*item*/) const noexcept
            {
                return {};
            }

            /// @brief Calls @p kernel.
            template <typename Kernel>
            [[gnu::always_inline]] constexpr auto run_item(const Kernel& kernel,
                                                           std::uint64_t /*slice*/,
                                                           std::uint64_t /*row*/,
                                                           std::uint64_t /*column*/) const
                -> std::void_t<decltype(kernel())>
            {
                call_kernel(kernel);
            }
    };
} // namespace SushiSYCL::Api
