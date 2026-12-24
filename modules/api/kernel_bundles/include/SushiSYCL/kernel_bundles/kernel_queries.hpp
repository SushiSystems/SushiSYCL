/**************************************************************************/
/* kernel_queries.hpp                                                     */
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
 * @file kernel_queries.hpp
 * @brief Declares the questions how a kernel runs on a device.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/kernel_slots/kernel_facts.hpp>

namespace SushiSYCL::Api
{
    /// @brief Marks a question to a kernel: a type with `return_type` and `read(facts)`.
    struct KernelQuestion
    {
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info::kernel_device_specific
        {
            /// @brief Asks for the most work-items of a group.
            struct work_group_size : SushiSYCL::Api::KernelQuestion
            {
                    using return_type = std::size_t;

                    /// @brief Returns the answer @p facts hold.
                    [[nodiscard]] static constexpr return_type
                    read(const SushiSYCL::Runtime::KernelFacts& facts) noexcept
                    {
                        return static_cast<return_type>(facts.largest_group);
                    }
            };

            /// @brief Asks for the number that divides the sizes of groups that run best.
            struct preferred_work_group_size_multiple : SushiSYCL::Api::KernelQuestion
            {
                    using return_type = std::size_t;

                    /// @brief Returns the answer @p facts hold.
                    [[nodiscard]] static constexpr return_type
                    read(const SushiSYCL::Runtime::KernelFacts& facts) noexcept
                    {
                        return static_cast<return_type>(facts.group_multiple);
                    }
            };

            /// @brief Asks for the bytes of memory each work-item keeps.
            struct private_mem_size : SushiSYCL::Api::KernelQuestion
            {
                    using return_type = std::size_t;

                    /// @brief Returns the answer @p facts hold.
                    [[nodiscard]] static constexpr return_type
                    read(const SushiSYCL::Runtime::KernelFacts& facts) noexcept
                    {
                        return static_cast<return_type>(facts.private_bytes);
                    }
            };

            /// @brief Asks for the most work-items of a sub-group.
            struct max_sub_group_size : SushiSYCL::Api::KernelQuestion
            {
                    using return_type = std::uint32_t;

                    /// @brief Returns the answer @p facts hold.
                    [[nodiscard]] static constexpr return_type
                    read(const SushiSYCL::Runtime::KernelFacts& facts) noexcept
                    {
                        return static_cast<return_type>(facts.largest_sub_group);
                    }
            };

            /// @brief Asks for the most sub-groups of a group.
            struct max_num_sub_groups : SushiSYCL::Api::KernelQuestion
            {
                    using return_type = std::uint32_t;

                    /// @brief Returns the answer @p facts hold.
                    [[nodiscard]] static constexpr return_type
                    read(const SushiSYCL::Runtime::KernelFacts& facts) noexcept
                    {
                        return static_cast<return_type>(
                            (facts.largest_group + facts.largest_sub_group - 1) /
                            facts.largest_sub_group);
                    }
            };
        } // namespace info::kernel_device_specific
    } // namespace sushisycl_v0
} // namespace sycl
