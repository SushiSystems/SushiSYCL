/**************************************************************************/
/* compile_host_architecture.cpp                                          */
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
 * @file compile_host_architecture.cpp
 * @brief Checks that the host's target names its instruction set.
 * @author Mustafa Garip
 * @see tests/device/target_host/README.md
 */

#include <SushiSYCL/target_host/host_architecture.hpp>

#include <SushiSYCL/target_host/host_target.hpp>

static_assert(SushiSYCL::target_architecture_v<SushiSYCL::TargetHost::HostTarget> ==
              SushiSYCL::TargetHost::K_HOST_ARCHITECTURE);
static_assert(SushiSYCL::TargetHost::K_HOST_ARCHITECTURE == 0 ||
              SushiSYCL::architecture_family(SushiSYCL::TargetHost::K_HOST_ARCHITECTURE) ==
                  SushiSYCL::ArchitectureFamily::X86);
