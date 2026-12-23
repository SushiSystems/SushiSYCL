/**************************************************************************/
/* usm_pointers.hpp                                                       */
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
 * @file usm_pointers.hpp
 * @brief Declares the functions that look up and free a USM pointer.
 * @author Mustafa Garip
 * @see modules/api/usm_allocation/README.md
 */

#pragma once

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/usm_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds what is known of a pointer.
    struct FoundAllocation
    {
            DeviceHandle device = nullptr;                     /**< Owns it; null without one. */
            sycl::usm::alloc kind = sycl::usm::alloc::unknown; /**< Says what kind it is of. */
    };

    /// @brief Looks for the allocation @p pointer points into among the devices of @p context.
    [[nodiscard]] inline FoundAllocation find_allocation(const void* pointer,
                                                         const sycl::context& context)
    {
        for (const sycl::device& device : context.get_devices())
        {
            const DeviceHandle handle = DeviceAccess::handle_of(device);
            bool is_found = false;
            AllocationKind kind = AllocationKind::Device;
            require(find_usm(handle, pointer, is_found, kind), "a query of a pointer");
            if (is_found)
            {
                return {handle, kind == AllocationKind::Device ? sycl::usm::alloc::device
                                : kind == AllocationKind::Host ? sycl::usm::alloc::host
                                                               : sycl::usm::alloc::shared};
            }
        }
        return {};
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns the kind of the allocation @p pointer points into.
        [[nodiscard]] inline usm::alloc get_pointer_type(const void* pointer, const context& owner)
        {
            return SushiSYCL::Api::find_allocation(pointer, owner).kind;
        }

        /// @brief Returns the device of the allocation @p pointer points into; host memory belongs
        /// to the first device of the context.
        /// @throws sycl::exception with `errc::invalid` for a pointer into no allocation.
        [[nodiscard]] inline device get_pointer_device(const void* pointer, const context& owner)
        {
            const SushiSYCL::Api::DeviceHandle found =
                SushiSYCL::Api::find_allocation(pointer, owner).device;
            for (const device& member : owner.get_devices())
            {
                if (SushiSYCL::Api::DeviceAccess::handle_of(member) == found)
                {
                    return member;
                }
            }
            throw exception(make_error_code(errc::invalid),
                            "the pointer belongs to no allocation of the context");
        }

        /// @brief Frees the allocation that starts at @p pointer; null does nothing.
        /// @pre No command uses it any more.
        /// @throws sycl::exception with `errc::invalid` for a pointer into no allocation.
        inline void free(void* pointer, const context& owner)
        {
            if (pointer == nullptr)
            {
                return;
            }
            const SushiSYCL::Api::DeviceHandle found =
                SushiSYCL::Api::find_allocation(pointer, owner).device;
            if (found == nullptr)
            {
                throw exception(make_error_code(errc::invalid),
                                "the pointer belongs to no allocation of the context");
            }
            SushiSYCL::Api::require(SushiSYCL::Api::free_usm(found, pointer), "a free");
        }

        /// @brief Frees the allocation that starts at @p pointer, as the call with a context does.
        inline void free(void* pointer, const queue& user)
        {
            free(pointer, user.get_context());
        }
    } // namespace sushisycl_v0
} // namespace sycl
