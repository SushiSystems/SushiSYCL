/**************************************************************************/
/* resource_request.hpp                                                   */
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
 * @file resource_request.hpp
 * @brief Declares an object of another interface as the program hands it to the library.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/imported_resources/external_mem_handle_type.hpp>
#include <SushiSYCL/imported_resources/external_semaphore_handle_type.hpp>
#include <SushiSYCL/imported_resources/resource_handles.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds the kind of an object and its one name.
    struct ResourceRequest
    {
            std::uint32_t kind = 0;     /**< Is the number of its handle type. */
            void* handle = nullptr;     /**< Is an NT handle, or null. */
            const void* name = nullptr; /**< Is the name of an NT object, or null. */
            int file_descriptor = -1;   /**< Is a file descriptor, or -1. */
    };

    /// @brief Returns whether @p type is a file descriptor.
    [[nodiscard]] constexpr bool
    is_file(sycl::ext::oneapi::experimental::external_mem_handle_type type) noexcept
    {
        using Type = sycl::ext::oneapi::experimental::external_mem_handle_type;
        return type == Type::opaque_fd || type == Type::dma_buf;
    }

    /// @brief Returns whether @p type is a file descriptor.
    [[nodiscard]] constexpr bool
    is_file(sycl::ext::oneapi::experimental::external_semaphore_handle_type type) noexcept
    {
        using Type = sycl::ext::oneapi::experimental::external_semaphore_handle_type;
        return type == Type::opaque_fd || type == Type::timeline_fd;
    }

    /// @brief Throws `errc::invalid` unless a handle's type fits the type of its resource.
    inline void require_fitting(bool fits)
    {
        if (!fits)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "the handle type does not belong to the type of the resource");
        }
    }

    /// @brief Returns the request for @p resource, a handle of @p type.
    /// @throws sycl::exception with `errc::invalid` when the two do not fit; the next two as well.
    template <typename HandleType>
    [[nodiscard]] ResourceRequest
    request_of(const sycl::ext::oneapi::experimental::resource_fd& resource, HandleType type)
    {
        require_fitting(is_file(type));
        return {static_cast<std::uint32_t>(type), nullptr, nullptr, resource.file_descriptor};
    }

    /// @brief Returns the request for @p resource, a handle of @p type.
    template <typename HandleType>
    [[nodiscard]] ResourceRequest
    request_of(const sycl::ext::oneapi::experimental::resource_win32_handle& resource,
               HandleType type)
    {
        require_fitting(!is_file(type));
        return {static_cast<std::uint32_t>(type), resource.handle, nullptr, -1};
    }

    /// @brief Returns the request for @p resource, a handle of @p type.
    template <typename HandleType>
    [[nodiscard]] ResourceRequest
    request_of(const sycl::ext::oneapi::experimental::resource_win32_name& resource,
               HandleType type)
    {
        require_fitting(!is_file(type));
        return {static_cast<std::uint32_t>(type), nullptr, resource.name, -1};
    }
} // namespace SushiSYCL::Api
