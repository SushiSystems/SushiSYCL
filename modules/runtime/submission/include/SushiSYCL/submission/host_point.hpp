/**************************************************************************/
/* host_point.hpp                                                         */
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
 * @file host_point.hpp
 * @brief Declares a point that the host reaches, such as the end of a host task.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    class HostMarkRecord;

    /**
     * @brief Owns a point that is reached when its owner says so.
     *
     * Queues and host tasks may be put behind its mark before that. The point is reached at the end
     * of the object at the latest.
     */
    class HostPoint final
    {
        public:
            /// @brief Makes a point that its owner reaches after the marks of @p behind.
            [[nodiscard]] static Result<HostPoint> create(std::vector<Mark> behind);

            HostPoint(const HostPoint&) = delete;
            HostPoint& operator=(const HostPoint&) = delete;
            HostPoint(HostPoint&& other) noexcept;
            HostPoint& operator=(HostPoint&&) = delete;
            ~HostPoint();

            /// @brief Returns the mark of the point.
            [[nodiscard]] const Mark& mark() const noexcept;

            /**
             * @brief Reaches the point; the calling thread issues what was held back by it.
             *
             * @param failure Fails the commands behind the point, unless it is `Status::Ok`.
             * @pre It has not been reached.
             */
            void reach(Status failure) noexcept;

        private:
            /// @brief Owns the point @p record, which @p mark names.
            HostPoint(HostMarkRecord& record, const Mark& mark) noexcept;

            HostMarkRecord* record_;
            Mark mark_;
    };
} // namespace SushiSYCL::Runtime
