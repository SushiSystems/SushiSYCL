/**************************************************************************/
/* scratch_block.hpp                                                      */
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
 * @file scratch_block.hpp
 * @brief Declares ScratchBlock, memory a kernel borrows.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Points to the two parts of the memory a kernel borrows.
    struct ScratchBlock
    {
            std::uint32_t* counters = nullptr; /**< Points to the counters. */
            void* bytes = nullptr;             /**< Points to the bytes, aligned to 64. */
    };
} // namespace SushiSYCL::Runtime
