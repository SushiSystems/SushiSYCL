/**************************************************************************/
/* kernel_name.hpp                                                        */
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
 * @file kernel_name.hpp
 * @brief Declares the type that names a kernel to the front end.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <type_traits>

namespace SushiSYCL
{
    /// @brief Is the name of the kernel whose object is an @p Argument: @p Name, or the argument's
    /// own type where @p Name is `void`.
    template <typename Name, typename Argument>
    using KernelName = std::conditional_t<std::is_void_v<Name>, Argument, Name>;

    /// @brief Names the form of the kernel @p Name that runs a range without an item past its end.
    template <typename Name>
    struct FullRange;
} // namespace SushiSYCL
