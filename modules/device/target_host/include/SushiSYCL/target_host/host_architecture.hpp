/**************************************************************************/
/* host_architecture.hpp                                                  */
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
 * @file host_architecture.hpp
 * @brief Numbers the instruction set the host's kernels are compiled for.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/target_contract/architecture_number.hpp>

namespace SushiSYCL::TargetHost
{
#if defined(__x86_64__) || defined(_M_X64)
    /// @brief Is the architecture of this pass.
    inline constexpr std::uint64_t K_HOST_ARCHITECTURE =
        architecture_number(ArchitectureFamily::X86, 64);
#else
    /// @brief Is the architecture of this pass: one without a number.
    inline constexpr std::uint64_t K_HOST_ARCHITECTURE = 0;
#endif
} // namespace SushiSYCL::TargetHost
