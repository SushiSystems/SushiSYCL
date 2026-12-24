/**************************************************************************/
/* compile_vendor_versions.cpp                                            */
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
 * @file compile_vendor_versions.cpp
 * @brief Checks that every vendor's versions keep their family.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/vendor_versions.hpp>

using namespace SushiSYCL;

static_assert(architecture_family(Extension::nvidia_version(8, 6)) == ArchitectureFamily::Nvidia);
static_assert(architecture_family(Extension::amd_version(10, 3, 6)) == ArchitectureFamily::Amd);
static_assert(architecture_family(Extension::intel_version(12, 55, 8)) ==
              ArchitectureFamily::Intel);
static_assert(architecture_family(Extension::x86_version()) == ArchitectureFamily::X86);
