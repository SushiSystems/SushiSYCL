/**************************************************************************/
/* find_kernel_bundle.hpp                                                 */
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
 * @file find_kernel_bundle.hpp
 * @brief Declares how a program gets the bundle of its kernels for some devices.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <algorithm>
#include <vector>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/kernel_bundles/bundle_record.hpp>
#include <SushiSYCL/kernel_bundles/bundle_state.hpp>
#include <SushiSYCL/kernel_bundles/kernel_bundle.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Returns the kernels @p ids, ready for those of @p devices they were compiled for.
         *
         * @throws sycl::exception with `errc::invalid` without a device, for one outside @p owner,
         * and for a kernel that runs on none of them.
         */
        template <bundle_state State>
        [[nodiscard]] kernel_bundle<State> get_kernel_bundle(const context& owner,
                                                             const std::vector<device>& devices,
                                                             const std::vector<kernel_id>& ids)
        {
            SushiSYCL::Api::require_members(owner, devices);
            for (const kernel_id& id : ids)
            {
                if (!SushiSYCL::Api::runs_on_any(id, devices))
                {
                    throw exception(make_error_code(errc::invalid),
                                    "a kernel was compiled for none of the devices");
                }
            }
            return SushiSYCL::Api::BundleAccess::make<State>(
                {owner, SushiSYCL::Api::without_repeats(devices),
                 SushiSYCL::Api::without_repeats(ids)});
        }

        /// @brief Returns every kernel of the program that runs on one of @p devices.
        /// @throws sycl::exception with `errc::invalid` without a device or for one outside @p owner.
        template <bundle_state State>
        [[nodiscard]] kernel_bundle<State> get_kernel_bundle(const context& owner,
                                                             const std::vector<device>& devices)
        {
            SushiSYCL::Api::require_members(owner, devices);
            std::vector<kernel_id> ids = get_kernel_ids();
            ids.erase(std::remove_if(ids.begin(), ids.end(),
                                     [&devices](const kernel_id& id)
                                     {
                                         return !SushiSYCL::Api::runs_on_any(id, devices);
                                     }),
                      ids.end());
            return SushiSYCL::Api::BundleAccess::make<State>(
                {owner, SushiSYCL::Api::without_repeats(devices), std::move(ids)});
        }

        /// @brief Returns the kernel @p KernelName for @p devices, as above.
        template <typename KernelName, bundle_state State>
        [[nodiscard]] kernel_bundle<State> get_kernel_bundle(const context& owner,
                                                             const std::vector<device>& devices)
        {
            return get_kernel_bundle<State>(owner, devices, {get_kernel_id<KernelName>()});
        }

        /// @brief Returns the kernels @p ids for every device of @p owner, as above.
        template <bundle_state State>
        [[nodiscard]] kernel_bundle<State> get_kernel_bundle(const context& owner,
                                                             const std::vector<kernel_id>& ids)
        {
            return get_kernel_bundle<State>(owner, owner.get_devices(), ids);
        }

        /// @brief Returns every kernel of the program that runs on a device of @p owner.
        template <bundle_state State>
        [[nodiscard]] kernel_bundle<State> get_kernel_bundle(const context& owner)
        {
            return get_kernel_bundle<State>(owner, owner.get_devices());
        }

        /// @brief Returns the kernel @p KernelName for every device of @p owner, as above.
        template <typename KernelName, bundle_state State>
        [[nodiscard]] kernel_bundle<State> get_kernel_bundle(const context& owner)
        {
            return get_kernel_bundle<KernelName, State>(owner, owner.get_devices());
        }

        /// @brief Returns whether each of @p ids runs on one of @p devices.
        /// @throws sycl::exception with `errc::invalid` without a device or for one outside @p owner.
        template <bundle_state State>
        [[nodiscard]] bool has_kernel_bundle(const context& owner,
                                             const std::vector<device>& devices,
                                             const std::vector<kernel_id>& ids)
        {
            SushiSYCL::Api::require_members(owner, devices);
            return State == bundle_state::executable &&
                   std::all_of(ids.begin(), ids.end(),
                               [&devices](const kernel_id& id)
                               {
                                   return SushiSYCL::Api::runs_on_any(id, devices);
                               });
        }

        /// @brief Returns whether a kernel of the program runs on one of @p devices.
        /// @throws sycl::exception with `errc::invalid` without a device or for one outside @p owner.
        template <bundle_state State>
        [[nodiscard]] bool has_kernel_bundle(const context& owner,
                                             const std::vector<device>& devices)
        {
            SushiSYCL::Api::require_members(owner, devices);
            const std::vector<kernel_id> ids = get_kernel_ids();
            return State == bundle_state::executable &&
                   std::any_of(ids.begin(), ids.end(),
                               [&devices](const kernel_id& id)
                               {
                                   return SushiSYCL::Api::runs_on_any(id, devices);
                               });
        }

        /// @brief Returns whether the kernel @p KernelName runs on one of @p devices, as above.
        template <typename KernelName, bundle_state State>
        [[nodiscard]] bool has_kernel_bundle(const context& owner,
                                             const std::vector<device>& devices)
        {
            return has_kernel_bundle<State>(owner, devices, {get_kernel_id<KernelName>()});
        }

        /// @brief Returns whether each of @p ids runs on a device of @p owner.
        template <bundle_state State>
        [[nodiscard]] bool has_kernel_bundle(const context& owner,
                                             const std::vector<kernel_id>& ids)
        {
            return has_kernel_bundle<State>(owner, owner.get_devices(), ids);
        }

        /// @brief Returns whether a kernel of the program runs on a device of @p owner.
        template <bundle_state State>
        [[nodiscard]] bool has_kernel_bundle(const context& owner)
        {
            return has_kernel_bundle<State>(owner, owner.get_devices());
        }

        /// @brief Returns whether the kernel @p KernelName runs on a device of @p owner.
        template <typename KernelName, bundle_state State>
        [[nodiscard]] bool has_kernel_bundle(const context& owner)
        {
            return has_kernel_bundle<KernelName, State>(owner, owner.get_devices());
        }

        /// @brief Returns whether each of @p ids runs on @p target.
        [[nodiscard]] inline bool is_compatible(const std::vector<kernel_id>& ids,
                                                const device& target)
        {
            return std::all_of(ids.begin(), ids.end(),
                               [&target](const kernel_id& id)
                               {
                                   return SushiSYCL::Api::runs_on(id, target);
                               });
        }

        /// @brief Returns whether the kernel @p KernelName runs on @p target.
        template <typename KernelName>
        [[nodiscard]] bool is_compatible(const device& target)
        {
            return is_compatible({get_kernel_id<KernelName>()}, target);
        }
    } // namespace sushisycl_v0
} // namespace sycl
