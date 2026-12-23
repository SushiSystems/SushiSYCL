/**************************************************************************/
/* local_memory_request.hpp                                               */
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
 * @file local_memory_request.hpp
 * @brief Declares how an accessor asks a command group for local memory.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstddef>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class handler;
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /**
     * @brief Adds @p size bytes to the local memory every work-group of @p group's kernel shares.
     *
     * `SushiSYCL/queues/handler.hpp` defines it.
     *
     * @return Where they start, in bytes from the start of that memory.
     */
    [[nodiscard]] inline std::size_t reserve_local_memory(sycl::handler& group, std::size_t size,
                                                          std::size_t alignment);
} // namespace SushiSYCL::Api
