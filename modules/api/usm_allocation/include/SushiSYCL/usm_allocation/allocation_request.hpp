/**************************************************************************/
/* allocation_request.hpp                                                 */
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
 * @file allocation_request.hpp
 * @brief Declares the one path every allocation of USM takes.
 * @author Mustafa Garip
 * @see modules/api/usm_allocation/README.md
 */

#pragma once

#include <cstddef>
#include <limits>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/context_access.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/usm_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds the library's name of a kind and the aspect a device needs for it.
    struct AllocationRule
    {
            AllocationKind kind;   /**< Names the kind. */
            sycl::aspect required; /**< Names the aspect. */
    };

    /// @brief Returns the rule of @p kind.
    /// @throws sycl::exception with `errc::invalid` for `usm::alloc::unknown`.
    [[nodiscard]] inline AllocationRule rule_of(sycl::usm::alloc kind)
    {
        switch (kind)
        {
            case sycl::usm::alloc::host:
                return {AllocationKind::Host, sycl::aspect::usm_host_allocations};
            case sycl::usm::alloc::device:
                return {AllocationKind::Device, sycl::aspect::usm_device_allocations};
            case sycl::usm::alloc::shared:
                return {AllocationKind::Shared, sycl::aspect::usm_shared_allocations};
            case sycl::usm::alloc::unknown: break;
        }
        throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                              "an allocation is of the kind host, device or shared");
    }

    /**
     * @brief Allocates @p size bytes of @p kind.
     *
     * @return Null when there is no memory, or for an alignment that is no power of two.
     * @throws sycl::exception with `errc::invalid` for a device outside the context, and with
     *         `errc::feature_not_supported` for one without that kind of memory.
     */
    [[nodiscard]] inline void* allocate(sycl::usm::alloc kind, std::size_t alignment,
                                        std::size_t size, const sycl::device& device,
                                        const sycl::context& context)
    {
        const AllocationRule rule = rule_of(kind);
        if (!ContextAccess::holds(context, device))
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "the device of an allocation belongs to its context");
        }
        if (!device.has(rule.required))
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::feature_not_supported),
                                  "the device has no memory of this kind");
        }
        if ((alignment & (alignment - 1)) != 0)
        {
            return nullptr;
        }
        void* pointer = nullptr;
        const Status status =
            allocate_usm(DeviceAccess::handle_of(device), rule.kind, size, alignment, pointer);
        if (status == Status::OutOfDeviceMemory || status == Status::OutOfHostMemory)
        {
            return nullptr;
        }
        require(status, "an allocation");
        return pointer;
    }

    /// @brief Allocates room for @p count elements, as `allocate` does for bytes.
    template <typename Element>
    [[nodiscard]] Element* allocate_array(sycl::usm::alloc kind, std::size_t alignment,
                                          std::size_t count, const sycl::device& device,
                                          const sycl::context& context)
    {
        if (count > (std::numeric_limits<std::size_t>::max)() / sizeof(Element))
        {
            return nullptr;
        }
        const std::size_t needed = alignment < alignof(Element) ? alignof(Element) : alignment;
        return static_cast<Element*>(
            allocate(kind, needed, count * sizeof(Element), device, context));
    }
} // namespace SushiSYCL::Api
