/**************************************************************************/
/* kernel.hpp                                                             */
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
 * @file kernel.hpp
 * @brief Declares `sycl::kernel`, a kernel ready to run.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/kernel_bundles/bundle_record.hpp>
#include <SushiSYCL/kernel_bundles/bundle_state.hpp>
#include <SushiSYCL/kernel_bundles/kernel_access.hpp>
#include <SushiSYCL/kernel_bundles/kernel_id.hpp>
#include <SushiSYCL/kernel_bundles/kernel_queries.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class queue;

        template <bundle_state State>
        class kernel_bundle;

        /// @brief Is a kernel of a bundle; copies are equal.
        class kernel
        {
            public:
                kernel() = delete;

                /// @brief Returns the backend of the bundle's devices.
                [[nodiscard]] backend get_backend() const noexcept
                {
                    return bundle_->owner.get_backend();
                }

                /// @brief Returns the context of the bundle.
                [[nodiscard]] context get_context() const
                {
                    return bundle_->owner;
                }

                /// @brief Returns the bundle the kernel is from; `kernel_bundle.hpp` defines it.
                [[nodiscard]] kernel_bundle<bundle_state::executable> get_kernel_bundle() const;

                /**
                 * @brief Answers @p Param for @p asked.
                 *
                 * @throws sycl::exception with `errc::invalid` for a device outside the bundle, and
                 * with `errc::feature_not_supported` for one the kernel was not compiled for.
                 */
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_info(const device& asked) const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::KernelQuestion, Param>,
                                  "A kernel answers the descriptors of "
                                  "info::kernel_device_specific.");
                    if (!SushiSYCL::Api::holds(bundle_->devices, asked))
                    {
                        throw exception(make_error_code(errc::invalid),
                                        "the device is not one of the kernel's bundle");
                    }
                    SushiSYCL::Runtime::KernelFacts facts;
                    SushiSYCL::Api::require(SushiSYCL::Api::describe_kernel(
                                                SushiSYCL::Api::KernelIdAccess::reference_of(id_),
                                                SushiSYCL::Api::DeviceAccess::handle_of(asked),
                                                facts),
                                            "a query of a kernel");
                    return Param::read(facts);
                }

                /// @brief Answers @p Param for launches of the kernel on @p target; @p arguments are
                /// what the descriptor of the extension takes.
                template <typename Param, typename... Arguments>
                [[nodiscard]] typename Param::return_type
                ext_oneapi_get_info(const queue& target, const Arguments&... arguments) const
                {
                    return Param::read(id_, target, arguments...);
                }

                friend bool operator==(const kernel& left, const kernel& right) noexcept
                {
                    return left.id_ == right.id_ && left.bundle_ == right.bundle_;
                }

                friend bool operator!=(const kernel& left, const kernel& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend class kernel_bundle<bundle_state::executable>;
                friend struct std::hash<kernel>;

                /// @brief Is the kernel @p id of @p bundle, which holds it.
                kernel(const kernel_id& id, SushiSYCL::Api::BundleShare bundle) noexcept
                    : id_(id), bundle_(std::move(bundle))
                {
                }

                kernel_id id_;
                SushiSYCL::Api::BundleShare bundle_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes a kernel; equal ones have equal hashes.
template <>
struct std::hash<sycl::kernel>
{
        std::size_t operator()(const sycl::kernel& kernel) const noexcept
        {
            return std::hash<sycl::kernel_id>()(kernel.id_) ^
                   std::hash<SushiSYCL::Api::BundleShare>()(kernel.bundle_);
        }
};
