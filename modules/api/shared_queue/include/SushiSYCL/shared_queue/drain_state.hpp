/**************************************************************************/
/* drain_state.hpp                                                        */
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
 * @file drain_state.hpp
 * @brief Says how far the device is with what it got.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says whether the device has done with an object; the later value is the later end.
    enum class DrainState : std::uint8_t
    {
        Drained, /**< The device has done with it. */
        Running, /**< The device ends it without the host. */
        Held,    /**< Something the host has yet to do comes first. */
    };

    /// @brief Returns the state of commands that end at @p mark; a device that answers no longer
    /// has done with them.
    [[nodiscard]] DrainState drain_state_of(const Runtime::Mark& mark);
} // namespace SushiSYCL::Api
