/**************************************************************************/
/* dependency_list.hpp                                                    */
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
 * @file dependency_list.hpp
 * @brief Declares the events a command waits for, as the library reads them.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/events/event.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names the commands of events that outlive the list.
    class DependencyList final
    {
        public:
            /// @brief Lists nothing.
            DependencyList() = default;

            /// @brief Lists the command of @p event.
            explicit DependencyList(const sycl::event& event)
                : references_{EventAccess::reference_of(event)}
            {
            }

            /// @brief Lists the commands of @p events.
            explicit DependencyList(const std::vector<sycl::event>& events)
            {
                references_.reserve(events.size());
                for (const sycl::event& event : events)
                {
                    references_.push_back(EventAccess::reference_of(event));
                }
            }

            /// @brief Returns the list as the library reads it, valid while the list lives.
            [[nodiscard]] Dependencies view() const noexcept
            {
                return {references_.data(), references_.size()};
            }

        private:
            std::vector<EventReference> references_;
    };
} // namespace SushiSYCL::Api
