/**************************************************************************/
/* stack_switch.hpp                                                       */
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
 * @file stack_switch.hpp
 * @brief Declares the register switch between two stacks on Linux.
 * @author Mustafa Garip
 * @see modules/foundation/fiber/README.md
 */

#pragma once

#include <cstddef>

/**
 * @brief Keeps the registers a function preserves on the running stack and takes those of another.
 *
 * It returns on the other stack, where the call that suspended it was made.
 *
 * @param suspended Receives the stack pointer to go on with here.
 * @param resumed The stack pointer an earlier call or `prepare_stack` gave.
 */
extern "C" void sushisycl_switch_stack(void** suspended, void* resumed) noexcept;

namespace SushiSYCL
{
    /// @brief Prepares an empty stack so that the first switch to it calls @p start.
    /// @param top One past the highest byte of the stack, aligned to 16.
    /// @param start Never returns.
    /// @return The stack pointer to switch to.
    [[nodiscard]] void* prepare_stack(std::byte* top, void (*start)(void* parameter) noexcept,
                                      void* parameter) noexcept;
} // namespace SushiSYCL
