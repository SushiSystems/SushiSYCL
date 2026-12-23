/**************************************************************************/
/* exception.hpp                                                          */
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
 * @file exception.hpp
 * @brief Declares the exception every SYCL function throws.
 * @author Mustafa Garip
 * @see modules/api/exceptions/README.md
 */

#pragma once

#include <exception>
#include <memory>
#include <string>
#include <system_error>

#include <SushiSYCL/exceptions/errc.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class context;

        /**
         * @brief Holds an error code and what happened, and the context it happened in, if any.
         *
         * `SushiSYCL/devices/context.hpp` defines the functions that take or return a context.
         */
        class exception : public virtual std::exception
        {
            public:
                /// @brief Holds @p code and @p what.
                exception(std::error_code code, const std::string& what)
                    : code_(code), what_(std::make_shared<const std::string>(what))
                {
                }

                /// @brief Holds @p code and @p what.
                exception(std::error_code code, const char* what)
                    : exception(code, std::string(what))
                {
                }

                /// @brief Holds @p code and its own message.
                exception(std::error_code code) : exception(code, code.message())
                {
                }

                /// @brief Holds the code @p value of @p category and @p what.
                exception(int value, const std::error_category& category, const std::string& what)
                    : exception(std::error_code(value, category), what)
                {
                }

                /// @brief Holds the code @p value of @p category and @p what.
                exception(int value, const std::error_category& category, const char* what)
                    : exception(std::error_code(value, category), what)
                {
                }

                /// @brief Holds the code @p value of @p category and its own message.
                exception(int value, const std::error_category& category)
                    : exception(std::error_code(value, category))
                {
                }

                /// @brief Holds @p code and @p what, which happened in @p where.
                inline exception(context where, std::error_code code, const std::string& what);

                /// @brief Holds @p code and @p what, which happened in @p where.
                inline exception(context where, std::error_code code, const char* what);

                /// @brief Holds @p code and its own message, which happened in @p where.
                inline exception(context where, std::error_code code);

                /// @brief Returns the error code.
                [[nodiscard]] const std::error_code& code() const noexcept
                {
                    return code_;
                }

                /// @brief Returns the category of the error code.
                [[nodiscard]] const std::error_category& category() const noexcept
                {
                    return code_.category();
                }

                [[nodiscard]] const char* what() const noexcept override
                {
                    return what_->c_str();
                }

                /// @brief Returns whether the exception belongs to a context.
                [[nodiscard]] bool has_context() const noexcept
                {
                    return context_ != nullptr;
                }

                /// @brief Returns the context the exception belongs to.
                /// @throws sycl::exception with `errc::invalid` without one.
                [[nodiscard]] inline context get_context() const;

            private:
                std::error_code code_;
                // An exception is copied while another may be under way, so a copy allocates nothing.
                std::shared_ptr<const std::string> what_;
                std::shared_ptr<const context> context_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
