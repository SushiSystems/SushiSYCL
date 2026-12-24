/**************************************************************************/
/* bundle_record.hpp                                                      */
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
 * @file bundle_record.hpp
 * @brief Declares what the copies of a kernel bundle share.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <algorithm>
#include <memory>
#include <vector>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/context_access.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/kernel_bundles/kernel_access.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds the kernels of a bundle and where they run.
    struct BundleRecord
    {
            sycl::context owner;                  /**< Holds the devices. */
            std::vector<sycl::device> devices;    /**< Lists each device once. */
            std::vector<sycl::kernel_id> kernels; /**< Lists each kernel once. */
    };

    /// @brief Shares a record among the copies of a bundle and its kernels.
    using BundleShare = std::shared_ptr<const BundleRecord>;

    /// @brief Returns whether @p values holds @p value.
    template <typename Value>
    [[nodiscard]] bool holds(const std::vector<Value>& values, const Value& value) noexcept
    {
        return std::find(values.begin(), values.end(), value) != values.end();
    }

    /// @brief Returns @p values with each value once.
    template <typename Value>
    [[nodiscard]] std::vector<Value> without_repeats(const std::vector<Value>& values)
    {
        std::vector<Value> single;
        for (const Value& value : values)
        {
            if (!holds(single, value))
            {
                single.push_back(value);
            }
        }
        return single;
    }

    /// @brief Returns whether @p id was compiled for @p device, and loads it there.
    [[nodiscard]] inline bool runs_on(const sycl::kernel_id& id, const sycl::device& device)
    {
        const Status status =
            load_kernel(KernelIdAccess::reference_of(id), DeviceAccess::handle_of(device));
        if (status == Status::Unsupported)
        {
            return false;
        }
        require(status, "the load of a kernel");
        return true;
    }

    /// @brief Returns whether @p id was compiled for one of @p devices, and loads it on them all.
    [[nodiscard]] inline bool runs_on_any(const sycl::kernel_id& id,
                                          const std::vector<sycl::device>& devices)
    {
        bool runs = false;
        for (const sycl::device& device : devices)
        {
            runs = runs_on(id, device) || runs;
        }
        return runs;
    }

    /// @brief Throws `errc::invalid` unless @p devices has a device and each is one of @p owner.
    inline void require_members(const sycl::context& owner,
                                const std::vector<sycl::device>& devices)
    {
        const bool are_members = std::all_of(devices.begin(), devices.end(),
                                             [&owner](const sycl::device& device)
                                             {
                                                 return ContextAccess::holds(owner, device);
                                             });
        if (devices.empty() || !are_members)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "a kernel bundle needs a device, and each is of its context");
        }
    }
} // namespace SushiSYCL::Api
