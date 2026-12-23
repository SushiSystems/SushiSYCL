/**************************************************************************/
/* range_chunks.hpp                                                       */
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
 * @file range_chunks.hpp
 * @brief Declares into how many parts the host cuts a range.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::HostBackend
{
    /// @brief Returns how many parts keep @p workers busy when some parts take longer than others.
    [[nodiscard]] constexpr std::uint64_t range_chunks_for(std::uint32_t workers) noexcept
    {
        constexpr std::uint64_t K_CHUNKS_PER_WORKER = 4;
        return K_CHUNKS_PER_WORKER * workers;
    }
} // namespace SushiSYCL::HostBackend
