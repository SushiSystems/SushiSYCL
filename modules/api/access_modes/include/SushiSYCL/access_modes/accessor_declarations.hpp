/**************************************************************************/
/* accessor_declarations.hpp                                              */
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
 * @file accessor_declarations.hpp
 * @brief Declares the accessors for classes that only name them.
 * @author Mustafa Garip
 * @see modules/api/access_modes/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>

namespace SushiSYCL::Api
{
    /// @brief Is the mode of an accessor to a @p Data that names none.
    template <typename Data>
    inline constexpr sycl::access_mode K_DEFAULT_ACCESS_MODE =
        std::is_const_v<Data> ? sycl::access_mode::read : sycl::access_mode::read_write;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class handler;

        template <typename DataT, int Dimensions = 1,
                  access_mode AccessMode = SushiSYCL::Api::K_DEFAULT_ACCESS_MODE<DataT>,
                  target AccessTarget = target::device,
                  access::placeholder IsPlaceholder = access::placeholder::false_t>
        class accessor;

        template <typename DataT, int Dimensions = 1,
                  access_mode AccessMode = SushiSYCL::Api::K_DEFAULT_ACCESS_MODE<DataT>>
        class host_accessor;
    } // namespace sushisycl_v0
} // namespace sycl
