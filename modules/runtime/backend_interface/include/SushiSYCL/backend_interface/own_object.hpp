/**************************************************************************/
/* own_object.hpp                                                         */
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
 * @file own_object.hpp
 * @brief Declares the base through which a backend's class implements an interface.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/class_key.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Tells the key of @p Own, so that `as_own` finds it.
     *
     * @tparam Own The class that derives from this one, and no class derives from it.
     * @tparam Interface The interface it implements, which derives from `BackendObject`.
     */
    template <typename Own, typename Interface>
    class OwnObject : public Interface
    {
        private:
            [[nodiscard]] ClassKey class_key() const noexcept final
            {
                return class_key_of<Own>();
            }
    };
} // namespace SushiSYCL::Runtime
