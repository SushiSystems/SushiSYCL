/**************************************************************************/
/* stream_mark_record.hpp                                                 */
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
 * @file stream_mark_record.hpp
 * @brief Declares the point that a marker of a stream marks.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "mark_record.hpp"

namespace SushiSYCL::Runtime
{
    class HeldCommands;

    /// @brief Is a point in the stream of one queue; the pool that made it uses it again.
    class StreamMarkRecord final : public MarkRecord
    {
        public:
            /// @brief Marks its points with @p marker.
            explicit StreamMarkRecord(std::unique_ptr<Marker> marker) noexcept;

            Status wait() override;
            [[nodiscard]] Result<bool> is_reached() override;
            [[nodiscard]] const Marker* marker() const noexcept override;
            [[nodiscard]] std::optional<Status> put_ahead_of(Stream& stream,
                                                             std::uint32_t backend) const override;
            [[nodiscard]] bool has_passed() const noexcept override;
            [[nodiscard]] bool belongs_to(const MarkPool& other) const noexcept override;
            void list_blockers(std::vector<Mark>& blockers) const override;
            void retire() noexcept override;

            /// @brief Marks the point behind the commands @p stream has now.
            Status record_in(Stream& stream);

            std::shared_ptr<MarkPool> pool;             /**< Points to its pool in use. */
            std::shared_ptr<const HeldCommands> holder; /**< Holds the record back, if anything. */
            StreamMarkRecord* next = nullptr;           /**< Points to the next free record. */

        private:
            std::unique_ptr<Marker> marker_;
    };
} // namespace SushiSYCL::Runtime
