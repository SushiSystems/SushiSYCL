/**************************************************************************/
/* empty_command.hpp                                                      */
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
 * @file empty_command.hpp
 * @brief Declares the command that does nothing.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Takes a number in a queue, so that an event can name what was issued before it.
    struct EmptyCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            /// @brief Gives @p stream nothing.
            Status run(Runtime::Stream& /*stream*/) const noexcept
            {
                return Status::Ok;
            }

            /// @brief Returns the command itself.
            [[nodiscard]] EmptyCommand held() const noexcept
            {
                return *this;
            }
    };
} // namespace SushiSYCL::Api
