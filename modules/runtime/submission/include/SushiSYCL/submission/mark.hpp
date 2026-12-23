/**************************************************************************/
/* mark.hpp                                                               */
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
 * @file mark.hpp
 * @brief Declares a point in the order of a queue.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <chrono>
#include <cstdint>
#include <memory>

#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    class IssueWaiter;
    class MarkRecord;

    /**
     * @brief Names the point behind the commands a queue had when the mark was made, or one that
     *        the host reaches.
     *
     * Copies name the same point. A mark may outlive its queue, but not the queue's context. Any
     * thread may use one; a mark that was moved from may only be assigned to or destroyed.
     */
    class Mark final
    {
        public:
            /// @brief Takes a share of @p record, whose type only the sources of the module know.
            explicit Mark(MarkRecord& record) noexcept;

            Mark(const Mark& other) noexcept;
            Mark(Mark&& other) noexcept;
            Mark& operator=(const Mark& other) noexcept;
            Mark& operator=(Mark&& other) noexcept;
            ~Mark();

            /// @brief Returns whether the point is in a stream or reached, so that no work of the
            /// host is left before it.
            [[nodiscard]] bool is_issued() const noexcept;

            /// @brief Lets @p waiter go on once the point is issued.
            /// @return False when it is issued already; the waiter is not called then.
            [[nodiscard]] bool wake_when_issued(std::shared_ptr<IssueWaiter> waiter) const noexcept;

            /// @brief Blocks the calling thread until the point is reached.
            /// @return The failure of a command before the point, or `Status::Ok`; and at once
            /// `Status::SelfWait` for a point behind an `OwedPoint` of this thread.
            Status wait() const;

            /// @brief Returns whether the point is reached.
            [[nodiscard]] Result<bool> is_reached() const;

            /// @brief Returns the failure known so far of a command before the point, or
            /// `Status::Ok`.
            Status status() const noexcept;

            /// @brief Returns the number of the last command before the point.
            [[nodiscard]] std::uint64_t sequence() const noexcept;

            /**
             * @brief Returns the time from @p earlier to this mark.
             *
             * @pre Both marks belong to one queue, and it has reached them.
             * @return `Status::Unsupported` when the queue is untimed or the host reaches a point.
             */
            [[nodiscard]] Result<std::chrono::nanoseconds> elapsed_since(const Mark& earlier) const;

            /**
             * @brief Returns when the point was reached, on the clock of the host.
             *
             * @pre It is reached.
             * @return `Status::Unsupported` when the queue is untimed or the host reaches the point.
             */
            [[nodiscard]] Result<std::chrono::steady_clock::time_point> reached_at() const;

            /// @brief Returns the record of the point for the sources of the module.
            [[nodiscard]] MarkRecord& record() const noexcept;

        private:
            /// @brief Gives the share back.
            void release() noexcept;

            MarkRecord* record_;
    };
} // namespace SushiSYCL::Runtime
