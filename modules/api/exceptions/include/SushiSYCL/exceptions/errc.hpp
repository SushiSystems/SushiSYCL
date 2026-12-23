/**************************************************************************/
/* errc.hpp                                                               */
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
 * @file errc.hpp
 * @brief Declares the error codes of SYCL.
 * @author Mustafa Garip
 * @see modules/api/exceptions/README.md
 */

#pragma once

#include <string>
#include <system_error>
#include <type_traits>

#include <SushiSYCL/version/export.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Names the reason of a `sycl::exception`.
        enum class errc : unsigned int
        {
            success = 0,           /**< Nothing failed. */
            runtime,               /**< The runtime or a device failed. */
            kernel,                /**< A kernel failed. */
            accessor,              /**< An accessor was used wrongly. */
            nd_range,              /**< A work-group size does not fit its range. */
            event,                 /**< An event was used wrongly. */
            kernel_argument,       /**< A kernel argument was wrong. */
            build,                 /**< A kernel could not be built. */
            invalid,               /**< The call was wrong. */
            memory_allocation,     /**< There was no memory. */
            platform,              /**< A platform failed. */
            profiling,             /**< There is no profiling information. */
            feature_not_supported, /**< The device does not offer the feature. */
            kernel_not_supported,  /**< The kernel does not run on the device. */
            backend_mismatch,      /**< Two objects belong to different backends. */
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Names the errors of SYCL and describes each.
    class SyclErrorCategory final : public std::error_category
    {
        public:
            [[nodiscard]] const char* name() const noexcept override
            {
                return "sycl";
            }

            [[nodiscard]] std::string message(int condition) const override
            {
                switch (static_cast<sycl::errc>(condition))
                {
                    case sycl::errc::success: return "success";
                    case sycl::errc::runtime: return "the runtime or the device failed";
                    case sycl::errc::kernel: return "a kernel failed";
                    case sycl::errc::accessor: return "an accessor was used wrongly";
                    case sycl::errc::nd_range: return "the work-group size does not fit the range";
                    case sycl::errc::event: return "an event was used wrongly";
                    case sycl::errc::kernel_argument: return "a kernel argument was wrong";
                    case sycl::errc::build: return "a kernel could not be built";
                    case sycl::errc::invalid: return "the call was wrong";
                    case sycl::errc::memory_allocation: return "there was no memory";
                    case sycl::errc::platform: return "a platform failed";
                    case sycl::errc::profiling: return "there is no profiling information";
                    case sycl::errc::feature_not_supported:
                        return "the device does not offer the feature";
                    case sycl::errc::kernel_not_supported:
                        return "the kernel does not run on the device";
                    case sycl::errc::backend_mismatch:
                        return "two objects belong to different backends";
                }
                return "unknown";
            }
    };

    /// @brief Returns the one category every binary of the process compares with.
    [[nodiscard]] SUSHISYCL_API const std::error_category& shared_error_category() noexcept;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns the category of the error codes of SYCL.
        [[nodiscard]] inline const std::error_category& sycl_category() noexcept
        {
#if defined(_ITERATOR_DEBUG_LEVEL) && _ITERATOR_DEBUG_LEVEL != 0
            // A string of the library has another layout than one of this binary.
            static const SushiSYCL::Api::SyclErrorCategory category;
            return category;
#else
            return SushiSYCL::Api::shared_error_category();
#endif
        }

        /// @brief Returns the error code of @p code.
        [[nodiscard]] inline std::error_code make_error_code(errc code) noexcept
        {
            return {static_cast<int>(code), sycl_category()};
        }
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Lets `std::error_code` take a `sycl::errc`.
template <>
struct std::is_error_code_enum<sycl::errc> : std::true_type
{
};
