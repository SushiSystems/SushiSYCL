/**************************************************************************/
/* may_copy_bytes.hpp                                                     */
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
 * @file may_copy_bytes.hpp
 * @brief Says which values a command takes to copy their bytes to a device.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <type_traits>

namespace SushiSYCL
{
    /**
     * @brief Says whether nothing in a @p Value speaks against a copy of its bytes.
     *
     * A destructor that does something is the mark of a type that owns something, and such a type
     * is refused. The copy constructor does not decide: that of `std::tuple` is written out in some
     * standard libraries and still copies the bytes.
     */
    template <typename Value>
    inline constexpr bool may_copy_bytes_v = std::is_trivially_destructible_v<Value>;
} // namespace SushiSYCL
