/**************************************************************************/
/* function_finder.hpp                                                    */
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
 * @file function_finder.hpp
 * @brief Declares FunctionFinder, which fills a table with functions of a library.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#pragma once

#include <functional>
#include <utility>

#include <SushiSYCL/dynamic_library/named_function.hpp>

namespace SushiSYCL
{
    /// @brief Looks functions up by name and remembers the first one that is missing.
    class FunctionFinder final
    {
        public:
            /// @brief Returns the address of a function by its name, or null without one.
            using LookUp = std::function<void*(const char* name)>;

            /// @brief Asks @p look_up.
            explicit FunctionFinder(LookUp look_up) : look_up_(std::move(look_up))
            {
            }

            /// @brief Sets @p function to the function @p name, which must exist.
            /// @param name Is never freed.
            template <typename Signature>
            FunctionFinder& find(NamedFunction<Signature>& function, const char* name)
            {
                find_optional(function, name);
                if (!function && missing_ == nullptr)
                {
                    missing_ = name;
                }
                return *this;
            }

            /// @brief Sets @p function to the function @p name, or to no function without one.
            /// @param name Is never freed.
            template <typename Signature>
            FunctionFinder& find_optional(NamedFunction<Signature>& function, const char* name)
            {
                using Pointer = typename NamedFunction<Signature>::Pointer;
                function = NamedFunction<Signature>(reinterpret_cast<Pointer>(look_up_(name)), name);
                return *this;
            }

            /// @brief Returns the first function `find` missed, or null.
            [[nodiscard]] const char* missing() const noexcept
            {
                return missing_;
            }

        private:
            LookUp look_up_;
            const char* missing_ = nullptr;
    };
} // namespace SushiSYCL
