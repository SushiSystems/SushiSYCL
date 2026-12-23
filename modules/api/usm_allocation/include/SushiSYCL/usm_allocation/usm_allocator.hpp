/**************************************************************************/
/* usm_allocator.hpp                                                      */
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
 * @file usm_allocator.hpp
 * @brief Declares the allocator that gives containers USM.
 * @author Mustafa Garip
 * @see modules/api/usm_allocation/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/allocation_request.hpp>
#include <SushiSYCL/usm_allocation/usm_pointers.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Allocates host or shared memory for a container of the host.
         *
         * @tparam AllocKind `usm::alloc::host` or `usm::alloc::shared`.
         * @tparam Alignment A power of two, or 0 for the alignment of @p T.
         */
        template <typename T, usm::alloc AllocKind, std::size_t Alignment = 0>
        class usm_allocator
        {
                static_assert(AllocKind == usm::alloc::host || AllocKind == usm::alloc::shared,
                              "A container of the host needs host or shared memory.");

            public:
                using value_type = T;
                using propagate_on_container_copy_assignment = std::true_type;
                using propagate_on_container_move_assignment = std::true_type;
                using propagate_on_container_swap = std::true_type;

                /// @brief Names the allocator of another element type.
                template <typename Other>
                struct rebind
                {
                        using other = usm_allocator<Other, AllocKind, Alignment>;
                };

                /// @brief Allocates for @p target, a device of @p owner.
                usm_allocator(const context& owner, const device& target,
                              const property_list& /*properties*/ = {})
                    : context_(owner), device_(target)
                {
                }

                /// @brief Allocates for the device of @p user.
                usm_allocator(const queue& user, const property_list& properties = {})
                    : usm_allocator(user.get_context(), user.get_device(), properties)
                {
                }

                /// @brief Allocates where @p other does.
                template <typename Other>
                usm_allocator(const usm_allocator<Other, AllocKind, Alignment>& other) noexcept
                    : context_(other.context_), device_(other.device_)
                {
                }

                /// @brief Allocates room for @p count elements.
                /// @throws sycl::exception with `errc::memory_allocation` when there is none.
                [[nodiscard]] T* allocate(std::size_t count)
                {
                    T* const pointer = SushiSYCL::Api::allocate_array<T>(AllocKind, Alignment,
                                                                         count, device_, context_);
                    if (pointer == nullptr)
                    {
                        throw exception(make_error_code(errc::memory_allocation),
                                        "there is no memory for a container");
                    }
                    return pointer;
                }

                /// @brief Frees the room at @p pointer.
                void deallocate(T* pointer, std::size_t /*count*/)
                {
                    free(pointer, context_);
                }

                friend bool operator==(const usm_allocator& left,
                                       const usm_allocator& right) noexcept
                {
                    return left.context_ == right.context_ && left.device_ == right.device_;
                }

                friend bool operator!=(const usm_allocator& left,
                                       const usm_allocator& right) noexcept
                {
                    return !(left == right);
                }

            private:
                template <typename, usm::alloc, std::size_t>
                friend class usm_allocator;

                context context_;
                device device_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
