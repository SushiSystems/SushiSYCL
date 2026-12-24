/**************************************************************************/
/* kernel_needs.hpp                                                       */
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
 * @file kernel_needs.hpp
 * @brief Declares KernelNeeds, where a kernel type says what a launch of it must offer.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>

namespace SushiSYCL
{
    /**
     * @brief Holds what each launch of a @p Kernel must offer; most kernels ask for nothing.
     *
     * A specialisation gives both constants. One for a kernel that wraps another hands on what the
     * inner one asks for.
     */
    template <typename Kernel, typename = void>
    struct KernelNeeds
    {
            static constexpr GroupNeeds K_GROUPS{};  /**< Says which work-groups it takes. */
            static constexpr DeviceNeeds K_DEVICE{}; /**< Says which devices it takes. */
    };
} // namespace SushiSYCL
