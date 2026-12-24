/**************************************************************************/
/* trap_refusal.hpp                                                       */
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
 * @file trap_refusal.hpp
 * @brief Declares how a GPU ends a kernel that asks for what the device lacks.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

namespace SushiSYCL::GpuBuiltins
{
    /// @brief Ends a kernel with a trap, after which the queue reports a kernel fault.
    struct TrapRefusal
    {
            /// @brief Ends the kernel because the device cannot do @p operation.
            [[noreturn]] static void refuse(const char* operation) noexcept
            {
                static_cast<void>(operation);
                __builtin_trap();
            }
    };
} // namespace SushiSYCL::GpuBuiltins
