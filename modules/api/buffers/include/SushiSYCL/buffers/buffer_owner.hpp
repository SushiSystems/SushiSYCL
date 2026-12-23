/**************************************************************************/
/* buffer_owner.hpp                                                       */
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
 * @file buffer_owner.hpp
 * @brief Owns a buffer of the library until its end.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <SushiSYCL/buffers/shared_buffer_access.hpp>
#include <SushiSYCL/exceptions/failure.hpp>

namespace SushiSYCL::Api
{
    /// @brief Makes a buffer of the library and ends it, which may wait for commands.
    class BufferOwner final
    {
        public:
            /// @brief Makes the buffer @p request describes and takes over its callbacks.
            /// @throws sycl::exception The callbacks belong to the caller then.
            explicit BufferOwner(const BufferRequest& request)
            {
                require(create_buffer(request, buffer_), "making a buffer");
            }

            BufferOwner(const BufferOwner&) = delete;
            BufferOwner& operator=(const BufferOwner&) = delete;
            BufferOwner(BufferOwner&&) = delete;
            BufferOwner& operator=(BufferOwner&&) = delete;

            ~BufferOwner()
            {
                end_buffer(*buffer_);
            }

            /// @brief Returns the buffer.
            [[nodiscard]] SharedBuffer& get() const noexcept
            {
                return *buffer_;
            }

        private:
            SharedBuffer* buffer_ = nullptr;
    };
} // namespace SushiSYCL::Api
