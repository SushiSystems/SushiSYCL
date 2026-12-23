/**************************************************************************/
/* plain_request.hpp                                                      */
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
 * @file plain_request.hpp
 * @brief Describes a buffer over the memory of a test.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/status/status.hpp>

/// @brief Returns the request for a buffer of the @p size bytes from @p data on; its end adds one to
/// @p ends.
[[nodiscard]] inline SushiSYCL::Api::BufferRequest plain_request(void* data, std::size_t size,
                                                                 int& ends)
{
    SushiSYCL::Api::BufferRequest request;
    request.size = size;
    request.alignment = alignof(std::max_align_t);
    request.host_data = data;
    request.host_memory = {&ends, nullptr, [](void* count) noexcept
                           {
                               ++*static_cast<int*>(count);
                           }};
    return request;
}
