/**************************************************************************/
/* kernel_queue_queries.hpp                                               */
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
 * @file kernel_queue_queries.hpp
 * @brief Declares the question how many work-groups of a kernel run at once.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/item_shapes/work_size_of.hpp>
#include <SushiSYCL/kernel_bundles/kernel_access.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>
#include <SushiSYCL/queues/queue.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::info::kernel_queue_specific
        {
            /// @brief Asks how many work-groups a launch with `use_root_sync` may have.
            struct max_num_work_groups
            {
                    using return_type = std::size_t;

                    /**
                     * @brief Returns how many groups of @p size work-items and @p local_bytes of
                     *        dynamic local memory the device of @p target runs at once.
                     *
                     * It is 0 when the device cannot run the kernel so.
                     *
                     * @throws sycl::exception with `errc::invalid` for a group without a work-item.
                     */
                    template <int Dimensions>
                    [[nodiscard]] static return_type
                    read(const kernel_id& kernel, const queue& target,
                         const range<Dimensions>& size, std::size_t local_bytes = 0)
                    {
                        if (size.size() == 0)
                        {
                            throw exception(make_error_code(errc::invalid),
                                            "a work-group has at least one work-item");
                        }
                        std::uint64_t count = 0;
                        SushiSYCL::Api::require(
                            SushiSYCL::Api::count_groups_at_once(
                                SushiSYCL::Api::KernelIdAccess::reference_of(kernel),
                                SushiSYCL::Api::DeviceAccess::handle_of(target.get_device()),
                                {SushiSYCL::Api::work_size_of(size), local_bytes}, count),
                            "a query of a kernel");
                        return static_cast<return_type>(count);
                    }
            };
        } // namespace ext::oneapi::experimental::info::kernel_queue_specific
    } // namespace sushisycl_v0
} // namespace sycl
