/**************************************************************************/
/* kernel_id.hpp                                                          */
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
 * @file kernel_id.hpp
 * @brief Declares `sycl::kernel_id` and how a program finds one.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/kernel_bundles/kernel_access.hpp>
#include <SushiSYCL/kernel_entry/front_end.hpp>
#include <SushiSYCL/kernel_entry/source_anchor.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    struct KernelIdAccess;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Names a kernel of the program.
        class kernel_id
        {
            public:
                kernel_id() = delete;

                /// @brief Returns the symbol of the type that names the kernel.
                [[nodiscard]] const char* get_name() const noexcept
                {
                    return kernel_->type_name;
                }

                friend bool operator==(const kernel_id& left, const kernel_id& right) noexcept
                {
                    return left.kernel_ == right.kernel_;
                }

                friend bool operator!=(const kernel_id& left, const kernel_id& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend struct SushiSYCL::Api::KernelIdAccess;
                friend struct std::hash<kernel_id>;

                /// @brief Names @p kernel.
                explicit kernel_id(SushiSYCL::Api::KernelReference kernel) noexcept
                    : kernel_(kernel)
                {
                }

                SushiSYCL::Api::KernelReference kernel_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Goes from the library's name of a kernel to the program's and back.
    struct KernelIdAccess
    {
            /// @brief Returns the program's name of @p kernel.
            [[nodiscard]] static sycl::kernel_id make(KernelReference kernel) noexcept
            {
                return sycl::kernel_id(kernel);
            }

            /// @brief Returns the library's name of @p id.
            [[nodiscard]] static KernelReference reference_of(const sycl::kernel_id& id) noexcept
            {
                return id.kernel_;
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Returns the kernel a queue launches under the name @p KernelName, or, unnamed, as an
         *        object of that type.
         *
         * A type launched unnamed over several kinds of ranges has several, and this is one of them.
         *
         * @throws sycl::exception with `errc::invalid` when the program launches no such kernel.
         */
        template <typename KernelName>
        [[nodiscard]] kernel_id get_kernel_id()
        {
#if SUSHISYCL_COMPILES_KERNELS
            SushiSYCL::Api::KernelReference kernel = nullptr;
            const SushiSYCL::Status status = SushiSYCL::Api::find_kernel(
                __builtin_sycl_unique_stable_name(KernelName), &SushiSYCL::K_SOURCE_ANCHOR, kernel);
            if (status == SushiSYCL::Status::Unsupported)
            {
                throw exception(make_error_code(errc::invalid),
                                "no queue of the program launches a kernel of this name");
            }
            SushiSYCL::Api::require(status, "the search for a kernel");
            return SushiSYCL::Api::KernelIdAccess::make(kernel);
#else
            static_assert(!std::is_same_v<KernelName, KernelName>,
                          "A source that names kernels is compiled by sushisycl++ with -fsycl.");
            throw exception(make_error_code(errc::invalid));
#endif
        }

        /// @brief Returns every kernel the program launches through a queue.
        [[nodiscard]] inline std::vector<kernel_id> get_kernel_ids()
        {
            std::size_t count = 0;
            SushiSYCL::Api::require(SushiSYCL::Api::list_kernels({}, count), "a list of kernels");
            std::vector<SushiSYCL::Api::KernelReference> kernels;
            // Another thread may load a binary between two calls.
            while (kernels.size() < count)
            {
                kernels.resize(count);
                SushiSYCL::Api::require(
                    SushiSYCL::Api::list_kernels({kernels.data(), kernels.size()}, count),
                    "a list of kernels");
            }
            kernels.resize(count);
            std::vector<kernel_id> ids;
            ids.reserve(count);
            for (const SushiSYCL::Api::KernelReference kernel : kernels)
            {
                ids.push_back(SushiSYCL::Api::KernelIdAccess::make(kernel));
            }
            return ids;
        }
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes the name of a kernel; equal ones have equal hashes.
template <>
struct std::hash<sycl::kernel_id>
{
        std::size_t operator()(const sycl::kernel_id& id) const noexcept
        {
            return std::hash<const void*>()(id.kernel_);
        }
};
