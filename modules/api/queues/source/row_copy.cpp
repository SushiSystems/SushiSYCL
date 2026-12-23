/**************************************************************************/
/* row_copy.cpp                                                           */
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
 * @file row_copy.cpp
 * @brief Splits a copy between two blocks of rows into copies a stream takes.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#include "row_copy.hpp"

#include <algorithm>

#include <SushiSYCL/backend_interface/strided_copy.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Counts the bytes of @p rows.
        std::size_t size_of(const ByteRows& rows) noexcept
        {
            return rows.row_size * rows.row_count * rows.slice_count;
        }

        /// @brief Returns whether @p rows have no gap.
        bool is_single(const ByteRows& rows) noexcept
        {
            return rows.row_count == 1 && rows.slice_count == 1;
        }

        /// @brief Returns @p rows with those that have no gap between them made one.
        ByteRows joined(ByteRows rows) noexcept
        {
            // Rows become one, then what were slices are the rows, and may become one too.
            for (int level = 0; level < 2; ++level)
            {
                if (rows.row_count == 1 || rows.row_stride == rows.row_size)
                {
                    rows = {rows.row_size * rows.row_count, rows.slice_count, 1, rows.slice_stride,
                            0};
                }
            }
            return rows;
        }

        /// @brief Returns bytes that lie side by side as rows like those of @p other.
        ByteRows cut_like(const ByteRows& other) noexcept
        {
            return {other.row_size, other.row_count, other.slice_count, other.row_size,
                    other.row_size * other.row_count};
        }

        /// @brief Walks over the stretches without a gap of a block of rows.
        class RowCursor final
        {
            public:
                /// @brief Stands at the first byte of @p rows.
                explicit RowCursor(const ByteRows& rows) noexcept : rows_(rows)
                {
                }

                /// @brief Returns how far the byte is from the first one.
                [[nodiscard]] std::size_t offset() const noexcept
                {
                    return slice_ * rows_.slice_stride + row_ * rows_.row_stride + byte_;
                }

                /// @brief Returns how many bytes there are up to the next gap.
                [[nodiscard]] std::size_t stretch() const noexcept
                {
                    return rows_.row_size - byte_;
                }

                /// @brief Goes @p size bytes on, at most up to the next gap.
                void advance(std::size_t size) noexcept
                {
                    byte_ += size;
                    if (byte_ == rows_.row_size)
                    {
                        byte_ = 0;
                        ++row_;
                    }
                    if (row_ == rows_.row_count)
                    {
                        row_ = 0;
                        ++slice_;
                    }
                }

            private:
                const ByteRows& rows_;
                std::size_t byte_ = 0;
                std::size_t row_ = 0;
                std::size_t slice_ = 0;
        };
    } // namespace

    RowCopy::RowCopy(void* destination, const ByteRows& destination_rows, const void* source,
                     const ByteRows& source_rows) noexcept
        : destination_(destination),
          source_(source),
          destination_rows_(joined(destination_rows)),
          source_rows_(joined(source_rows))
    {
        if (is_single(destination_rows_) && !is_single(source_rows_))
        {
            destination_rows_ = cut_like(source_rows_);
        }
        if (is_single(source_rows_) && !is_single(destination_rows_) &&
            source_rows_.row_size == size_of(destination_rows_))
        {
            source_rows_ = cut_like(destination_rows_);
        }
    }

    Status RowCopy::issue(Runtime::InOrderQueue& queue) const
    {
        const bool has_same_rows = source_rows_.row_size == destination_rows_.row_size &&
                                   source_rows_.row_count == destination_rows_.row_count;
        if (!has_same_rows || is_single(source_rows_))
        {
            return issue_pieces(queue);
        }
        Runtime::StridedCopy copy;
        copy.destination = destination_;
        copy.source = source_;
        copy.row_size = source_rows_.row_size;
        copy.row_count = source_rows_.row_count;
        copy.slice_count = source_rows_.slice_count;
        copy.destination_row_stride = destination_rows_.row_stride;
        copy.destination_slice_stride = destination_rows_.slice_stride;
        copy.source_row_stride = source_rows_.row_stride;
        copy.source_slice_stride = source_rows_.slice_stride;
        return queue.issue(Runtime::StridedCopyCommand{copy});
    }

    Status RowCopy::issue_pieces(Runtime::InOrderQueue& queue) const
    {
        RowCursor to(destination_rows_);
        RowCursor from(source_rows_);
        for (std::size_t rest = size_of(source_rows_); rest != 0;)
        {
            const std::size_t size = std::min({rest, to.stretch(), from.stretch()});
            const Status issued = queue.issue(
                Runtime::CopyCommand{static_cast<std::byte*>(destination_) + to.offset(),
                                     static_cast<const std::byte*>(source_) + from.offset(), size});
            if (issued != Status::Ok)
            {
                return issued;
            }
            to.advance(size);
            from.advance(size);
            rest -= size;
        }
        return Status::Ok;
    }
} // namespace SushiSYCL::Api
