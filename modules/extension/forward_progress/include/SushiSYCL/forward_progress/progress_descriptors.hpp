/**************************************************************************/
/* progress_descriptors.hpp                                               */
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
 * @file progress_descriptors.hpp
 * @brief Declares the questions how surely the parts of a launch go on.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/forward_progress/execution_scope.hpp>
#include <SushiSYCL/forward_progress/forward_progress_guarantee.hpp>
#include <SushiSYCL/forward_progress/progress_rules.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Holds the question the library answers for each scope but the launch, in their order.
    inline constexpr const char* K_PROGRESS_QUERIES[] = {"work_item_progress", "sub_group_progress",
                                                         "work_group_progress"};

    /// @brief Returns how surely @p device lets the threads of @p scope go on, relative to the
    /// thread that creates them.
    [[nodiscard]] inline std::uint8_t
    read_strength(Api::DeviceHandle device, sycl::ext::oneapi::experimental::execution_scope scope)
    {
        std::uint64_t strength = 0;
        const char* const query = K_PROGRESS_QUERIES[static_cast<std::size_t>(scope)];
        // A device without an answer promises nothing.
        return Api::ask_number(device, query, strength) == Status::Ok
                   ? static_cast<std::uint8_t>(strength)
                   : std::uint8_t{0};
    }

    /// @brief Asks which promises about the threads of @p Scope relative to @p CoordinationScope a
    /// device keeps.
    template <sycl::ext::oneapi::experimental::execution_scope Scope,
              sycl::ext::oneapi::experimental::execution_scope CoordinationScope>
    struct ProgressCapabilities : Api::DeviceQuestion
    {
            using return_type =
                std::vector<sycl::ext::oneapi::experimental::forward_progress_guarantee>;

            /// @brief Returns the answer of @p device, the strongest promise first.
            static return_type read(Api::DeviceHandle device)
            {
                using Candidate = sycl::ext::oneapi::experimental::execution_scope;
                using Guarantee = sycl::ext::oneapi::experimental::forward_progress_guarantee;
                std::uint8_t strength = strength_of(Guarantee::concurrent);
                for (const Candidate candidate :
                     {Candidate::work_item, Candidate::sub_group, Candidate::work_group})
                {
                    if (depends_on<Scope, CoordinationScope>(candidate))
                    {
                        strength = std::min(strength, read_strength(device, candidate));
                    }
                }
                return_type kept;
                for (const Guarantee guarantee :
                     {Guarantee::concurrent, Guarantee::parallel, Guarantee::weakly_parallel})
                {
                    if (strength_of(guarantee) <= strength)
                    {
                        kept.push_back(guarantee);
                    }
                }
                return kept;
            }
    };
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::info::device
        {
            /// @brief Lists the promises about work-groups a kernel may ask for, which wait for each
            /// other within @p CoordinationScope.
            template <execution_scope CoordinationScope>
            struct work_group_progress_capabilities
                : SushiSYCL::Extension::ProgressCapabilities<execution_scope::work_group,
                                                             CoordinationScope>
            {
            };

            /// @brief Lists the promises about sub-groups a kernel may ask for, which wait for each
            /// other within @p CoordinationScope.
            template <execution_scope CoordinationScope>
            struct sub_group_progress_capabilities
                : SushiSYCL::Extension::ProgressCapabilities<execution_scope::sub_group,
                                                             CoordinationScope>
            {
            };

            /// @brief Lists the promises about work-items a kernel may ask for, which wait for each
            /// other within @p CoordinationScope.
            template <execution_scope CoordinationScope>
            struct work_item_progress_capabilities
                : SushiSYCL::Extension::ProgressCapabilities<execution_scope::work_item,
                                                             CoordinationScope>
            {
            };
        } // namespace ext::oneapi::experimental::info::device
    } // namespace sushisycl_v0
} // namespace sycl
