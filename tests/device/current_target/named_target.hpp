/**************************************************************************/
/* named_target.hpp                                                       */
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
 * @file named_target.hpp
 * @brief Declares a target of its own for a compiler pass.
 * @author Mustafa Garip
 * @see tests/device/current_target/README.md
 */

#pragma once

#include <SushiSYCL/target_host/host_target.hpp>

/// @brief Is the host's target under another name.
struct NamedTarget : SushiSYCL::TargetHost::HostTarget
{
        static constexpr bool K_IS_NAMED_TARGET = true;
};

namespace SushiSYCL
{
    /// @brief Is the target of the pass that includes this header.
    using CurrentTarget = ::NamedTarget;
} // namespace SushiSYCL
