/**************************************************************************/
/* submit.hpp                                                             */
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
 * @file submit.hpp
 * @brief Declares submit and submit_with_event, which give a queue a command group.
 * @author Mustafa Garip
 * @see modules/extension/enqueue_functions/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/property_lists/properties.hpp>
#include <SushiSYCL/queues/queue.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Gives @p target the command of @p group and returns no event.
            template <typename CommandGroup>
            void submit(queue target, CommandGroup&& group)
            {
                target.submit(static_cast<CommandGroup&&>(group));
            }

            /// @brief Gives @p target the command of @p group; no property of SushiSYCL speaks of a
            /// command group.
            template <typename CommandGroup, typename Properties,
                      std::enable_if_t<is_property_list_v<Properties>, int> = 0>
            void submit(queue target, Properties, CommandGroup&& group)
            {
                static_assert(std::is_same_v<Properties, empty_properties_t>,
                              "No property describes a command group.");
                target.submit(static_cast<CommandGroup&&>(group));
            }

            /// @brief Gives @p target the command of @p group and returns its event.
            template <typename CommandGroup>
            event submit_with_event(queue target, CommandGroup&& group)
            {
                return target.submit(static_cast<CommandGroup&&>(group));
            }

            /// @brief Gives @p target the command of @p group and returns its event; no property of
            /// SushiSYCL speaks of a command group.
            template <typename CommandGroup, typename Properties,
                      std::enable_if_t<is_property_list_v<Properties>, int> = 0>
            event submit_with_event(queue target, Properties, CommandGroup&& group)
            {
                static_assert(std::is_same_v<Properties, empty_properties_t>,
                              "No property describes a command group.");
                return target.submit(static_cast<CommandGroup&&>(group));
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
