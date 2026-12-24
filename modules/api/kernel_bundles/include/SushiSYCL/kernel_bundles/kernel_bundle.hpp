/**************************************************************************/
/* kernel_bundle.hpp                                                      */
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
 * @file kernel_bundle.hpp
 * @brief Declares `sycl::kernel_bundle`, the kernels of a program that are ready for some devices.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/kernel_bundles/bundle_record.hpp>
#include <SushiSYCL/kernel_bundles/bundle_state.hpp>
#include <SushiSYCL/kernel_bundles/kernel.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>

namespace SushiSYCL::Api
{
    struct BundleAccess;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Holds kernels that are ready to run on its devices; copies share them.
        template <bundle_state State>
        class kernel_bundle
        {
                static_assert(State == bundle_state::executable,
                              "sushisycl++ compiles and links every kernel, so a bundle is "
                              "executable.");

            public:
                kernel_bundle() = delete;

                /// @brief Returns whether the bundle has no kernel.
                [[nodiscard]] bool empty() const noexcept
                {
                    return record_->kernels.empty();
                }

                /// @brief Returns the backend of the devices.
                [[nodiscard]] backend get_backend() const noexcept
                {
                    return record_->owner.get_backend();
                }

                /// @brief Returns the context the bundle was made for.
                [[nodiscard]] context get_context() const
                {
                    return record_->owner;
                }

                /// @brief Returns the devices the bundle was made for.
                [[nodiscard]] std::vector<device> get_devices() const
                {
                    return record_->devices;
                }

                /// @brief Returns the names of the kernels.
                [[nodiscard]] std::vector<kernel_id> get_kernel_ids() const
                {
                    return record_->kernels;
                }

                /// @brief Returns whether @p id is in the bundle.
                [[nodiscard]] bool has_kernel(const kernel_id& id) const noexcept
                {
                    return SushiSYCL::Api::holds(record_->kernels, id);
                }

                /// @brief Returns whether @p id is in the bundle and ready for @p target.
                [[nodiscard]] bool has_kernel(const kernel_id& id, const device& target) const
                {
                    return has_kernel(id) && SushiSYCL::Api::holds(record_->devices, target) &&
                           SushiSYCL::Api::runs_on(id, target);
                }

                /// @brief Returns whether the kernel @p KernelName is in the bundle.
                template <typename KernelName>
                [[nodiscard]] bool has_kernel() const
                {
                    return has_kernel(get_kernel_id<KernelName>());
                }

                /// @brief Returns whether the kernel @p KernelName is in the bundle and ready for
                /// @p target.
                template <typename KernelName>
                [[nodiscard]] bool has_kernel(const device& target) const
                {
                    return has_kernel(get_kernel_id<KernelName>(), target);
                }

                /// @brief Returns the kernel @p id.
                /// @throws sycl::exception with `errc::invalid` when the bundle does not have it.
                [[nodiscard]] kernel get_kernel(const kernel_id& id) const
                {
                    if (!has_kernel(id))
                    {
                        throw exception(make_error_code(errc::invalid),
                                        "the kernel bundle does not have the kernel");
                    }
                    return kernel(id, record_);
                }

                /// @brief Returns the kernel @p KernelName.
                /// @throws sycl::exception with `errc::invalid` when the bundle does not have it.
                template <typename KernelName>
                [[nodiscard]] kernel get_kernel() const
                {
                    return get_kernel(get_kernel_id<KernelName>());
                }

                friend bool operator==(const kernel_bundle& left,
                                       const kernel_bundle& right) noexcept
                {
                    return left.record_ == right.record_;
                }

                friend bool operator!=(const kernel_bundle& left,
                                       const kernel_bundle& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend class kernel;
                friend struct SushiSYCL::Api::BundleAccess;
                friend struct std::hash<kernel_bundle>;

                /// @brief Shares @p record.
                explicit kernel_bundle(SushiSYCL::Api::BundleShare record) noexcept
                    : record_(std::move(record))
                {
                }

                SushiSYCL::Api::BundleShare record_;
        };

        inline kernel_bundle<bundle_state::executable> kernel::get_kernel_bundle() const
        {
            return kernel_bundle<bundle_state::executable>(bundle_);
        }
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Makes the bundles SYCL has no constructor for.
    struct BundleAccess
    {
            /// @brief Returns a bundle of what @p record holds.
            template <sycl::bundle_state State>
            [[nodiscard]] static sycl::kernel_bundle<State> make(BundleRecord record)
            {
                return sycl::kernel_bundle<State>(
                    std::make_shared<const BundleRecord>(std::move(record)));
            }
    };
} // namespace SushiSYCL::Api

/// @brief Hashes a bundle; equal ones have equal hashes.
template <sycl::bundle_state State>
struct std::hash<sycl::kernel_bundle<State>>
{
        std::size_t operator()(const sycl::kernel_bundle<State>& bundle) const noexcept
        {
            return std::hash<SushiSYCL::Api::BundleShare>()(bundle.record_);
        }
};
