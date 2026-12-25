/**************************************************************************/
/* class_key.hpp                                                          */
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
 * @file class_key.hpp
 * @brief Declares the key that tells one class of a plugin from every other class.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

namespace SushiSYCL::Runtime
{
    /// @brief Names a class of one binary; a class compiled into two plugins has two keys.
    using ClassKey = const void*;

    /// @brief Returns the key of @p Class in the binary that asks.
    template <typename Class>
    [[nodiscard]] ClassKey class_key_of() noexcept
    {
        // A constant would share its address, since a linker folds constants of equal bytes.
        static char mark = 0;
        return &mark;
    }
} // namespace SushiSYCL::Runtime
