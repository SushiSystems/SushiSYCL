/**************************************************************************/
/* compile_architecture_number.cpp                                        */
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
 * @file compile_architecture_number.cpp
 * @brief Checks the order of architectures and how the one of a target is read.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/architecture_number.hpp>

using SushiSYCL::architecture_family;
using SushiSYCL::architecture_major;
using SushiSYCL::architecture_minor;
using SushiSYCL::architecture_number;
using SushiSYCL::architecture_revision;
using SushiSYCL::ArchitectureFamily;

namespace ArchitectureNumberChecks
{
    /// @brief States its architecture.
    struct Named
    {
            static constexpr std::uint64_t K_ARCHITECTURE =
                architecture_number(ArchitectureFamily::Amd, 10, 3, 6);
    };
} // namespace ArchitectureNumberChecks

static_assert(architecture_number(ArchitectureFamily::Nvidia, 8, 6) <
              architecture_number(ArchitectureFamily::Nvidia, 8, 9));
static_assert(architecture_number(ArchitectureFamily::Nvidia, 9, 0) <
              architecture_number(ArchitectureFamily::Nvidia, 10, 0));
static_assert(architecture_number(ArchitectureFamily::Amd, 9, 0, 10) <
              architecture_number(ArchitectureFamily::Amd, 9, 4, 0));
static_assert(architecture_family(architecture_number(ArchitectureFamily::Intel, 12, 55, 8)) ==
              ArchitectureFamily::Intel);
static_assert(architecture_major(architecture_number(ArchitectureFamily::Intel, 12, 55, 8)) == 12);
static_assert(architecture_minor(architecture_number(ArchitectureFamily::Intel, 12, 55, 8)) == 55);
static_assert(architecture_revision(architecture_number(ArchitectureFamily::Intel, 12, 55, 8)) ==
              8);
static_assert(architecture_family(0) == ArchitectureFamily::Unknown);
static_assert(SushiSYCL::target_architecture_v<ArchitectureNumberChecks::Named> ==
              ArchitectureNumberChecks::Named::K_ARCHITECTURE);
static_assert(SushiSYCL::target_architecture_v<int> == 0);
