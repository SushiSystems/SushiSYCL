/**************************************************************************/
/* ended_event_number.hpp                                                 */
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
 * @file ended_event_number.hpp
 * @brief Declares the library function that numbers the events without a command.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns a number that no earlier call returned, in any binary of the process.
    [[nodiscard]] SUSHISYCL_API std::uint64_t take_ended_event_number() noexcept;
} // namespace SushiSYCL::Api
