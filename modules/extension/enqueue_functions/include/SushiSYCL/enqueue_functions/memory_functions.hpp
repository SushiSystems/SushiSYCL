/**************************************************************************/
/* memory_functions.hpp                                                   */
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
 * @file memory_functions.hpp
 * @brief Declares the functions that copy, fill or describe memory and return no event.
 * @author Mustafa Garip
 * @see modules/extension/enqueue_functions/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Copies @p size bytes in @p target.
            inline void memcpy(queue target, void* destination, const void* source,
                               std::size_t size)
            {
                target.memcpy(destination, source, size);
            }

            /// @brief Copies @p size bytes as the command of @p group.
            inline void memcpy(handler& group, void* destination, const void* source,
                               std::size_t size)
            {
                group.memcpy(destination, source, size);
            }

            /// @brief Copies @p count elements in @p target.
            template <typename Element>
            void copy(queue target, const Element* source, Element* destination, std::size_t count)
            {
                target.copy(source, destination, count);
            }

            /// @brief Copies @p count elements as the command of @p group.
            template <typename Element>
            void copy(handler& group, const Element* source, Element* destination,
                      std::size_t count)
            {
                group.copy(source, destination, count);
            }

            /// @brief Writes the byte @p value to @p size bytes in @p target.
            inline void memset(queue target, void* destination, int value, std::size_t size)
            {
                target.memset(destination, value, size);
            }

            /// @brief Writes the byte @p value to @p size bytes as the command of @p group.
            inline void memset(handler& group, void* destination, int value, std::size_t size)
            {
                group.memset(destination, value, size);
            }

            /// @brief Writes @p pattern to @p count elements in @p target.
            template <typename Element>
            void fill(queue target, Element* destination, const Element& pattern, std::size_t count)
            {
                target.fill(destination, pattern, count);
            }

            /// @brief Writes @p pattern to @p count elements as the command of @p group.
            template <typename Element>
            void fill(handler& group, Element* destination, const Element& pattern,
                      std::size_t count)
            {
                group.fill(destination, pattern, count);
            }

            /// @brief Announces to @p target that the device will use @p size bytes of @p memory.
            inline void prefetch(queue target, void* memory, std::size_t size)
            {
                target.prefetch(memory, size);
            }

            /// @brief Announces the use of @p memory as the command of @p group.
            inline void prefetch(handler& group, void* memory, std::size_t size)
            {
                group.prefetch(memory, size);
            }

            /// @brief Describes to @p target how @p size bytes of @p memory are used.
            inline void mem_advise(queue target, void* memory, std::size_t size, int advice)
            {
                target.mem_advise(memory, size, advice);
            }

            /// @brief Describes the use of @p memory as the command of @p group.
            inline void mem_advise(handler& group, void* memory, std::size_t size, int advice)
            {
                group.mem_advise(memory, size, advice);
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
