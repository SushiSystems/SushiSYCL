/**************************************************************************/
/* access_kind.hpp                                                        */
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
 * @file access_kind.hpp
 * @brief Says what an accessor does with a buffer.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says where an accessor uses a buffer and what it does there.
    struct AccessKind
    {
            bool is_on_host = false; /**< Says whether it uses the host's copy. */
            bool needs_data = true;  /**< Says whether that copy must hold the data first. */
            bool writes = false;     /**< Says whether the data changes. */
    };

    /// @brief Returns the kind of an accessor with the mode @p Mode and the target @p Target.
    /// @param discards Says whether nothing of what the buffer held before is needed.
    template <sycl::access_mode Mode, sycl::target Target>
    [[nodiscard]] constexpr AccessKind access_kind(bool discards) noexcept
    {
        return {Target == sycl::target::host_task, !discards, is_writing_mode_v<Mode>};
    }
} // namespace SushiSYCL::Api
