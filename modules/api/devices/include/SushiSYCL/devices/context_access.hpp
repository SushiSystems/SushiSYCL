/**************************************************************************/
/* context_access.hpp                                                     */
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
 * @file context_access.hpp
 * @brief Reads what a context keeps for its queues.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>

namespace SushiSYCL::Api
{
    /// @brief Reads the parts of a context SYCL has no function for.
    struct ContextAccess
    {
            /// @brief Returns the handler the context was made with, which may be empty.
            [[nodiscard]] static const sycl::async_handler&
            handler_of(const sycl::context& context) noexcept
            {
                return context.record_->handler;
            }

            /// @brief Returns whether @p device is one of the context's.
            [[nodiscard]] static bool holds(const sycl::context& context,
                                            const sycl::device& device) noexcept
            {
                for (const sycl::device& member : context.record_->devices)
                {
                    if (member == device)
                    {
                        return true;
                    }
                }
                return false;
            }
    };
} // namespace SushiSYCL::Api
