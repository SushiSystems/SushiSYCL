/**************************************************************************/
/* kind_allocation.hpp                                                    */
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
 * @file kind_allocation.hpp
 * @brief Declares the functions that allocate memory of a kind the program names.
 * @author Mustafa Garip
 * @see modules/api/usm_allocation/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/allocation_request.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Allocates @p size bytes of @p kind; null when there is no memory.
        [[nodiscard]] inline void* malloc(std::size_t size, const device& target,
                                          const context& owner, usm::alloc kind,
                                          const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate(kind, 0, size, target, owner);
        }

        /// @brief Allocates @p count elements of @p kind; null when there is no memory.
        template <typename T>
        [[nodiscard]] T* malloc(std::size_t count, const device& target, const context& owner,
                                usm::alloc kind, const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate_array<T>(kind, 0, count, target, owner);
        }

        /// @brief Allocates aligned bytes of @p kind; null when there is no memory.
        [[nodiscard]] inline void* aligned_alloc(std::size_t alignment, std::size_t size,
                                                 const device& target, const context& owner,
                                                 usm::alloc kind,
                                                 const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate(kind, alignment, size, target, owner);
        }

        /// @brief Allocates aligned elements of @p kind; null when there is no memory.
        template <typename T>
        [[nodiscard]] T* aligned_alloc(std::size_t alignment, std::size_t count,
                                       const device& target, const context& owner, usm::alloc kind,
                                       const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate_array<T>(kind, alignment, count, target, owner);
        }

        /// @brief Allocates @p size bytes of @p kind for the device of @p user; null when there is no memory.
        [[nodiscard]] inline void* malloc(std::size_t size, const queue& user, usm::alloc kind,
                                          const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate(kind, 0, size, user.get_device(), user.get_context());
        }

        /// @brief Allocates @p count elements of @p kind for the device of @p user; null when there is no memory.
        template <typename T>
        [[nodiscard]] T* malloc(std::size_t count, const queue& user, usm::alloc kind,
                                const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate_array<T>(kind, 0, count, user.get_device(),
                                                     user.get_context());
        }

        /// @brief Allocates aligned bytes of @p kind for the device of @p user; null when there is no memory.
        [[nodiscard]] inline void* aligned_alloc(std::size_t alignment, std::size_t size,
                                                 const queue& user, usm::alloc kind,
                                                 const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate(kind, alignment, size, user.get_device(),
                                            user.get_context());
        }

        /// @brief Allocates aligned elements of @p kind for the device of @p user; null when there is no memory.
        template <typename T>
        [[nodiscard]] T* aligned_alloc(std::size_t alignment, std::size_t count, const queue& user,
                                       usm::alloc kind, const property_list& /*properties*/ = {})
        {
            return SushiSYCL::Api::allocate_array<T>(kind, alignment, count, user.get_device(),
                                                     user.get_context());
        }
    } // namespace sushisycl_v0
} // namespace sycl
