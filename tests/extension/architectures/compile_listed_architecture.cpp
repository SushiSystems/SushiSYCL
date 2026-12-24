/**************************************************************************/
/* compile_listed_architecture.cpp                                        */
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
 * @file compile_listed_architecture.cpp
 * @brief Checks which numbers name an architecture of the list.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/listed_architecture.hpp>

using SushiSYCL::Extension::listed_architecture;
using sycl::ext::oneapi::experimental::architecture;

static_assert(listed_architecture(SushiSYCL::Extension::nvidia_version(8, 6)) ==
              architecture::nvidia_gpu_sm_86);
static_assert(listed_architecture(SushiSYCL::Extension::amd_version(10, 3, 6)) ==
              architecture::amd_gpu_gfx1036);
static_assert(listed_architecture(SushiSYCL::Extension::intel_version(20, 1, 4)) ==
              architecture::intel_gpu_bmg_g21);
static_assert(listed_architecture(SushiSYCL::Extension::x86_version()) == architecture::x86_64);
static_assert(listed_architecture(SushiSYCL::Extension::nvidia_version(12, 0)) ==
              architecture::unknown);
static_assert(listed_architecture(0) == architecture::unknown);
