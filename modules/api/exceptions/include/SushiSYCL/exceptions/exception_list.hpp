/**************************************************************************/
/* exception_list.hpp                                                     */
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
 * @file exception_list.hpp
 * @brief Declares the failures handed to an asynchronous handler, and the handler.
 * @author Mustafa Garip
 * @see modules/api/exceptions/README.md
 */

#pragma once

#include <cstddef>
#include <exception>
#include <functional>
#include <utility>
#include <vector>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Lists the failures of commands that had already been submitted.
        class exception_list
        {
            public:
                using value_type = std::exception_ptr;
                using reference = value_type&;
                using const_reference = const value_type&;
                using size_type = std::size_t;
                using iterator = std::vector<value_type>::const_iterator;
                using const_iterator = iterator;

                /// @brief Lists @p failures; the library makes the lists.
                explicit exception_list(std::vector<value_type> failures) noexcept
                    : failures_(std::move(failures))
                {
                }

                /// @brief Returns the number of failures.
                [[nodiscard]] size_type size() const noexcept
                {
                    return failures_.size();
                }

                /// @brief Returns the place of the first failure.
                [[nodiscard]] iterator begin() const noexcept
                {
                    return failures_.begin();
                }

                /// @brief Returns the place behind the last failure.
                [[nodiscard]] iterator end() const noexcept
                {
                    return failures_.end();
                }

            private:
                std::vector<value_type> failures_;
        };

        /// @brief Takes the failures of commands that had already been submitted.
        using async_handler = std::function<void(exception_list)>;
    } // namespace sushisycl_v0
} // namespace sycl
