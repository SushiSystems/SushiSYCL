/**************************************************************************/
/* mark_record.hpp                                                        */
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
 * @file mark_record.hpp
 * @brief Declares the point that the copies of a mark share.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/failure_cell.hpp>
#include <SushiSYCL/submission/mark.hpp>

#include "issue_gate.hpp"

namespace SushiSYCL::Runtime
{
    class MarkPool;

    /**
     * @brief Is a point that work can be put behind.
     *
     * It is issued first and reached later. The questions below are for a point that has been
     * issued, except the last three.
     */
    class MarkRecord
    {
        public:
            MarkRecord() = default;
            MarkRecord(const MarkRecord&) = delete;
            MarkRecord& operator=(const MarkRecord&) = delete;
            MarkRecord(MarkRecord&&) = delete;
            MarkRecord& operator=(MarkRecord&&) = delete;
            virtual ~MarkRecord() = default;

            /// @brief Blocks the calling thread until the point is reached.
            /// @return The failure of a command before it.
            virtual Status wait() = 0;

            /// @brief Returns whether the point is reached.
            [[nodiscard]] virtual Result<bool> is_reached() = 0;

            /// @brief Returns the marker of the point, or null when the host reaches it.
            [[nodiscard]] virtual const Marker* marker() const noexcept = 0;

            /// @brief Holds @p stream, of the backend numbered @p backend, until the point.
            /// @return Nothing when streams of that backend cannot wait for it.
            [[nodiscard]] virtual std::optional<Status>
            put_ahead_of(Stream& stream, std::uint32_t backend) const = 0;

            /// @brief Returns whether the point is known to be reached, asking no backend.
            [[nodiscard]] virtual bool has_passed() const noexcept = 0;

            /// @brief Returns whether the queue of @p pool made the point.
            [[nodiscard]] virtual bool belongs_to(const MarkPool& pool) const noexcept = 0;

            /// @brief Adds the marks that have to be issued before this point to @p blockers.
            virtual void list_blockers(std::vector<Mark>& blockers) const = 0;

            /// @brief Ends the use of the point, which no mark names any more.
            virtual void retire() noexcept = 0;

            IssueGate gate;                        /**< Is open once the point is issued. */
            std::uint64_t sequence = 0;            /**< Numbers the last command before it. */
            std::shared_ptr<FailureCell> run;      /**< Holds the failure of its run. */
            std::atomic<std::uint32_t> holders{0}; /**< Counts the marks that name it. */
    };
} // namespace SushiSYCL::Runtime
