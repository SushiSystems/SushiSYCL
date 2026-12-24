/**************************************************************************/
/* progress_guarantee.hpp                                                 */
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
 * @file progress_guarantee.hpp
 * @brief Declares how surely a device lets work go on while other work waits for it.
 * @author Mustafa Garip
 * @see modules/runtime/group_progress/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Names a promise about the progress of a group or a work-item; a larger one is stronger.
    enum class ProgressGuarantee : std::uint8_t
    {
        WeaklyParallel, /**< It may stand still as long as others run. */
        Parallel,       /**< It goes on once it has started. */
        Concurrent,     /**< It starts and goes on. */
    };
} // namespace SushiSYCL::Runtime
