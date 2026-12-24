/**************************************************************************/
/* update_outcome.hpp                                                     */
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
 * @file update_outcome.hpp
 * @brief Declares the outcomes of an update of a graph.
 * @author Mustafa Garip
 */
#pragma once

#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Says what became of a graph that was asked to take other commands.
    enum class UpdateOutcome : std::uint8_t
    {
        Taken = 0,   /**< The launches that follow run the new commands. */
        Untaken = 1, /**< It is as it was, and a new object can take them. */
        Broken = 2,  /**< Some have changed, so none may follow; a new object can take them. */
    };
} // namespace SushiSYCL::Runtime
