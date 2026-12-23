/**************************************************************************/
/* held_buffer.hpp                                                        */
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
 * @file held_buffer.hpp
 * @brief Holds a buffer of the library in a test.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/shared_buffer/retired_buffers.hpp>
#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

/// @brief Gives the share of a buffer back.
struct ReleaseBuffer
{
        void operator()(SushiSYCL::Api::SharedBuffer* buffer) const noexcept
        {
            buffer->release();
        }
};

/// @brief Holds one share of a buffer.
using HeldBuffer = std::unique_ptr<SushiSYCL::Api::SharedBuffer, ReleaseBuffer>;

/// @brief Makes the buffer @p request describes, which goes to @p retired at its end.
[[nodiscard]] inline HeldBuffer hold_buffer(const SushiSYCL::Api::BufferRequest& request,
                                            SushiSYCL::Api::RetiredBuffers& retired)
{
    return HeldBuffer(new SushiSYCL::Api::SharedBuffer(request, retired));
}
