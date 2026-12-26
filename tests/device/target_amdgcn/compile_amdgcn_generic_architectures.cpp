/**************************************************************************/
/* compile_amdgcn_generic_architectures.cpp                               */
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
 * @file compile_amdgcn_generic_architectures.cpp
 * @brief Checks which GPUs a generic AMD architecture serves.
 * @author Mustafa Garip
 * @see tests/device/target_amdgcn/README.md
 */

#include <cstddef>

#include <SushiSYCL/target_amdgcn/amdgcn_architecture.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_generic_architectures.hpp>

using SushiSYCL::TargetAmdgcn::amdgcn_architecture;
using SushiSYCL::TargetAmdgcn::generic_architecture_serves;
using SushiSYCL::TargetAmdgcn::is_generic_architecture;

namespace
{
    /// @brief Says whether the literal @p name names a generic architecture.
    template <std::size_t Size>
    constexpr bool is_generic(const char (&name)[Size])
    {
        return is_generic_architecture(name, Size - 1);
    }

    /// @brief Says whether code for the literal @p name runs on the GPU @p gpu.
    template <std::size_t Size>
    constexpr bool serves(const char (&name)[Size], const char* gpu)
    {
        return generic_architecture_serves(name, Size - 1, amdgcn_architecture(gpu));
    }
} // namespace

static_assert(is_generic("gfx10-3-generic"));
static_assert(!is_generic("gfx10-3-generi"));
static_assert(!is_generic("gfx10-3-generic1"));
static_assert(!is_generic("gfx1036"));
static_assert(!is_generic(""));

static_assert(serves("gfx10-3-generic", "gfx1030"));
static_assert(serves("gfx10-3-generic", "gfx1036"));
static_assert(!serves("gfx10-3-generic", "gfx1013"));
static_assert(!serves("gfx10-3-generic", "gfx1100"));
static_assert(serves("gfx11-generic", "gfx1150"));
static_assert(!serves("gfx11-generic", "gfx1170"));
static_assert(!serves("gfx1036", "gfx1036"));
