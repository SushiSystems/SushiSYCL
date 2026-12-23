/**************************************************************************/
/* memory_queries.hpp                                                     */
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
 * @file memory_queries.hpp
 * @brief Declares the questions about a device's caches, local memory and atomic operations.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info
        {
            /// @brief Says what a device keeps in the cache in front of its memory.
            enum class global_mem_cache_type : std::uint8_t
            {
                none,       /**< It has no such cache. */
                read_only,  /**< What it reads. */
                read_write, /**< What it reads and writes. */
            };

            /// @brief Says where local memory is.
            enum class local_mem_type : std::uint8_t
            {
                none,   /**< There is none. */
                local,  /**< In a memory of its own. */
                global, /**< In the memory of the device. */
            };

            namespace device
            {
                /// @brief Asks for the size of the cache in front of the memory, in bytes; 0 is none or
                /// one the system hides.
                struct global_mem_cache_size
                    : SushiSYCL::Api::NumberQuestion<global_mem_cache_size, std::uint64_t>
                {
                        static constexpr const char* K_QUERY = "global_mem_cache_size";
                };

                /// @brief Asks for the size of a line of that cache, in bytes.
                struct global_mem_cache_line_size
                    : SushiSYCL::Api::NumberQuestion<global_mem_cache_line_size, std::uint32_t>
                {
                        static constexpr const char* K_QUERY = "global_mem_cache_line_size";
                };

                /// @brief Asks what that cache keeps.
                struct global_mem_cache_type : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = info::global_mem_cache_type;

                        /// @brief Returns `none` for a cache without a size.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            return global_mem_cache_size::read(device) == 0
                                       ? return_type::none
                                       : return_type::read_write;
                        }
                };

                /// @brief Asks where local memory is.
                struct local_mem_type : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = info::local_mem_type;

                        /// @brief Asks whether local memory is a memory of its own.
                        struct IsApart : SushiSYCL::Api::FlagQuestion<IsApart>
                        {
                                static constexpr const char* K_QUERY = "has_own_local_memory";
                        };

                        /// @brief Returns the answer of @p device.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            return IsApart::read(device) ? return_type::local : return_type::global;
                        }
                };

                /// @brief Asks which orders an `atomic_ref` takes.
                struct atomic_memory_order_capabilities
                    : SushiSYCL::Api::ListQuestion<atomic_memory_order_capabilities, memory_order>
                {
                        static constexpr const char* K_QUERY = "atomic_memory_order_capabilities";
                };

                /// @brief Asks which orders an `atomic_fence` takes.
                struct atomic_fence_order_capabilities
                    : SushiSYCL::Api::ListQuestion<atomic_fence_order_capabilities, memory_order>
                {
                        static constexpr const char* K_QUERY = "atomic_fence_order_capabilities";
                };

                /// @brief Asks which scopes an `atomic_ref` takes.
                struct atomic_memory_scope_capabilities
                    : SushiSYCL::Api::ListQuestion<atomic_memory_scope_capabilities, memory_scope>
                {
                        static constexpr const char* K_QUERY = "atomic_memory_scope_capabilities";
                };

                /// @brief Asks which scopes an `atomic_fence` takes.
                struct atomic_fence_scope_capabilities
                    : SushiSYCL::Api::ListQuestion<atomic_fence_scope_capabilities, memory_scope>
                {
                        static constexpr const char* K_QUERY = "atomic_fence_scope_capabilities";
                };
            } // namespace device
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl
