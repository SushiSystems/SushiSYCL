/**************************************************************************/
/* compile_device_type.cpp                                                */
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
 * @file compile_device_type.cpp
 * @brief Checks at compile time which type a kind of processor has.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/device_type.hpp>

using SushiSYCL::Api::device_type_of;
using SushiSYCL::Api::ProcessorKind;

static_assert(device_type_of(ProcessorKind::Cpu) == sycl::info::device_type::cpu);
static_assert(device_type_of(ProcessorKind::Gpu) == sycl::info::device_type::gpu);
static_assert(device_type_of(ProcessorKind::Accelerator) == sycl::info::device_type::accelerator);
