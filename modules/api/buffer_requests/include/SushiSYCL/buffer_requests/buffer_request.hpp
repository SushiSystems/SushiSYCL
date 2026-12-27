/**************************************************************************/
/* buffer_request.hpp                                                     */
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
 * @file buffer_request.hpp
 * @brief Says what a new buffer is like.
 * @author Mustafa Garip
 * @see modules/api/buffer_requests/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/buffer_requests/final_data_callbacks.hpp>
#include <SushiSYCL/buffer_requests/host_memory_callbacks.hpp>
#include <SushiSYCL/buffer_requests/host_mutex_callbacks.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says how large a buffer is, where its data is at the start and where it goes at the
    /// end.
    struct BufferRequest
    {
            std::size_t size = 0;      /**< Counts the bytes. */
            std::size_t alignment = 1; /**< Aligns the copies on devices; a power of two. */
            void* host_data = nullptr; /**< Points to the host's copy, which holds the data, or
                                                 is null. */
            const void* read_only = nullptr; /**< Points to memory that holds the data and that
                                                  nobody may write, or is null. */
            bool is_memory_lent = false;     /**< Says whether that memory is the program's again
                                                  once the buffer has ended. */
            HostMemoryCallbacks host_memory; /**< Allocates the host's copy when there is none. */
            FinalDataCallbacks final_data;   /**< Takes the data at the end. */
            HostMutexCallbacks host_mutex;   /**< Guards the host's copy, or names no mutex. */
    };
} // namespace SushiSYCL::Api
