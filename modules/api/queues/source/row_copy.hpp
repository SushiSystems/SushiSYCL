/**************************************************************************/
/* row_copy.hpp                                                           */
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
 * @file row_copy.hpp
 * @brief Splits a copy between two blocks of rows into copies a stream takes.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <optional>

#include <SushiSYCL/backend_interface/strided_copy.hpp>
#include <SushiSYCL/queues/byte_rows.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

namespace SushiSYCL::Api
{
    /// @brief Copies the bytes of one block of rows, row by row, into another one, whose rows may be
    /// longer or shorter.
    class RowCopy final
    {
        public:
            /// @brief Copies all bytes of @p source_rows from @p source on to @p destination on.
            /// @pre @p destination_rows have at least as many bytes.
            RowCopy(void* destination, const ByteRows& destination_rows, const void* source,
                    const ByteRows& source_rows) noexcept;

            /// @brief Issues the copies in @p lane, one after the other.
            /// @return The first failure.
            template <typename Lane>
            [[nodiscard]] Status issue(Lane& lane) const
            {
                if (const std::optional<Runtime::StridedCopy> copy = as_one_copy())
                {
                    return lane.issue(Runtime::StridedCopyCommand{*copy});
                }
                return give_pieces(
                    [&lane](const Runtime::CopyCommand& piece) -> Status
                    {
                        return lane.issue(piece);
                    });
            }

        private:
            /// @brief Returns the one command that does it, or nothing if the rows differ or have no
            /// gap.
            [[nodiscard]] std::optional<Runtime::StridedCopy> as_one_copy() const noexcept;

            /// @brief Calls @p give with a copy for each stretch of bytes that has no gap on either
            /// side.
            [[nodiscard]] Status
            give_pieces(const std::function<Status(const Runtime::CopyCommand&)>& give) const;

            void* destination_;
            const void* source_;
            ByteRows destination_rows_;
            ByteRows source_rows_;
    };
} // namespace SushiSYCL::Api
