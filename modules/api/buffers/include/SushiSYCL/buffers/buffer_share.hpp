/**************************************************************************/
/* buffer_share.hpp                                                       */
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
 * @file buffer_share.hpp
 * @brief Holds a share of a buffer of the library.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <utility>

#include <SushiSYCL/buffers/shared_buffer_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Keeps the copies of a buffer of the library alive.
    class BufferShare final
    {
        public:
            /// @brief Takes a share of @p buffer.
            explicit BufferShare(SharedBuffer& buffer) noexcept : buffer_(&buffer)
            {
                retain_buffer(buffer);
            }

            BufferShare(const BufferShare& other) noexcept : BufferShare(*other.buffer_)
            {
            }

            BufferShare(BufferShare&& other) noexcept
                : buffer_(std::exchange(other.buffer_, nullptr))
            {
            }

            BufferShare& operator=(BufferShare other) noexcept
            {
                std::swap(buffer_, other.buffer_);
                return *this;
            }

            ~BufferShare()
            {
                if (buffer_ != nullptr)
                {
                    release_buffer(*buffer_);
                }
            }

        private:
            SharedBuffer* buffer_;
    };
} // namespace SushiSYCL::Api
