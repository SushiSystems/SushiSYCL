/**************************************************************************/
/* backend_object.hpp                                                     */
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
 * @file backend_object.hpp
 * @brief Declares an object that a backend makes and gets back as its own class.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/class_key.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Knows its class, so that a backend tells its own objects from those of another one.
    class BackendObject
    {
        public:
            virtual ~BackendObject() = default;

            /**
             * @brief Returns the object as the class @p Own.
             *
             * @tparam Own A class derived from `OwnObject<Own, ...>`.
             * @return `Status::ForeignObject` for an object of another class or another plugin.
             */
            template <typename Own>
            [[nodiscard]] Result<Own*> as_own() noexcept
            {
                if (class_key() != class_key_of<Own>())
                {
                    return Status::ForeignObject;
                }
                return static_cast<Own*>(this);
            }

            /// @brief Returns the object as the class @p Own, as the function above does.
            template <typename Own>
            [[nodiscard]] Result<const Own*> as_own() const noexcept
            {
                if (class_key() != class_key_of<Own>())
                {
                    return Status::ForeignObject;
                }
                return static_cast<const Own*>(this);
            }

        private:
            /// @brief Returns the key of the object's class; `OwnObject` defines it.
            [[nodiscard]] virtual ClassKey class_key() const noexcept = 0;
    };
} // namespace SushiSYCL::Runtime
