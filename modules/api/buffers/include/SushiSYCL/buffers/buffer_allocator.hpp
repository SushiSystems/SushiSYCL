/**************************************************************************/
/* buffer_allocator.hpp                                                   */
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
 * @file buffer_allocator.hpp
 * @brief Names the allocator buffers have by default.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Allocates the host's copy of a buffer that names no allocator.
        template <typename T>
        using buffer_allocator = std::allocator<T>;
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Is true for a type that allocates.
    template <typename Candidate, typename = void>
    inline constexpr bool is_allocator_v = false;

    /// @brief Is the case of such a type.
    template <typename Candidate>
    inline constexpr bool is_allocator_v<
        Candidate, std::void_t<typename Candidate::value_type,
                               decltype(std::declval<Candidate&>().allocate(std::size_t{1}))>> =
        true;
} // namespace SushiSYCL::Api
