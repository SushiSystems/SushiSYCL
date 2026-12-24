/**************************************************************************/
/* named_function.hpp                                                     */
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
 * @file named_function.hpp
 * @brief Declares NamedFunction, a function of a loaded library and the name it was found under.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#pragma once

#include <utility>

namespace SushiSYCL
{
    /// @brief Is defined for the type of a function, such as `int(void*)`.
    template <typename Signature>
    class NamedFunction;

    /**
     * @brief Calls a function a library exports and knows its name, so a failure can be told without
     *        naming the function again.
     */
    template <typename Answer, typename... Arguments>
    class NamedFunction<Answer(Arguments...)> final
    {
        public:
            /// @brief Points to the function.
            using Pointer = Answer (*)(Arguments...);

            /// @brief Holds no function.
            constexpr NamedFunction() noexcept = default;

            /// @brief Holds the function at @p pointer, found under @p name, which is never freed.
            constexpr NamedFunction(Pointer pointer, const char* name) noexcept
                : pointer_(pointer), name_(name)
            {
            }

            /// @brief Puts the function at @p pointer in the place of the one before and keeps its
            /// name.
            constexpr NamedFunction& operator=(Pointer pointer) noexcept
            {
                pointer_ = pointer;
                return *this;
            }

            /// @brief Calls the function.
            /// @pre There is one.
            Answer operator()(Arguments... arguments) const
            {
                return pointer_(std::forward<Arguments>(arguments)...);
            }

            /// @brief Returns whether there is a function.
            [[nodiscard]] constexpr explicit operator bool() const noexcept
            {
                return pointer_ != nullptr;
            }

            /// @brief Returns the name, or an empty text for a function nobody looked up.
            [[nodiscard]] constexpr const char* name() const noexcept
            {
                return name_;
            }

        private:
            Pointer pointer_ = nullptr;
            const char* name_ = "";
    };
} // namespace SushiSYCL
