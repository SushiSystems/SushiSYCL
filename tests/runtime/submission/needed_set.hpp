/**************************************************************************/
/* needed_set.hpp                                                         */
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
 * @file needed_set.hpp
 * @brief Declares a command that runs after a failure too.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#pragma once

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/status.hpp>

/// @brief Is a set that runs after a failure too.
struct NeededSet
{
        static constexpr bool K_RUNS_AFTER_FAILURE = true;

        /// @brief Gives the set to @p stream.
        SushiSYCL::Status run(SushiSYCL::Runtime::Stream& stream) const
        {
            return stream.set(nullptr, {}, 1);
        }

        /// @brief Returns the set itself.
        NeededSet held() const noexcept
        {
            return *this;
        }
};
