/**************************************************************************/
/* compile_core_aspects.cpp                                               */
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
 * @file compile_core_aspects.cpp
 * @brief Checks at compile time that every aspect is a query of its own name.
 * @author Mustafa Garip
 * @see tests/runtime/device_info/README.md
 */

#include <SushiSYCL/device_info/core_aspects.hpp>

#include "distinct_names.hpp"

static_assert(are_distinct(
    SushiSYCL::Runtime::K_ASPECT_CPU.name(), SushiSYCL::Runtime::K_ASPECT_GPU.name(),
    SushiSYCL::Runtime::K_ASPECT_ACCELERATOR.name(), SushiSYCL::Runtime::K_ASPECT_FP16.name(),
    SushiSYCL::Runtime::K_ASPECT_FP64.name(), SushiSYCL::Runtime::K_ASPECT_ATOMIC64.name(),
    SushiSYCL::Runtime::K_ASPECT_QUEUE_PROFILING.name(),
    SushiSYCL::Runtime::K_ASPECT_USM_DEVICE.name(), SushiSYCL::Runtime::K_ASPECT_USM_HOST.name(),
    SushiSYCL::Runtime::K_ASPECT_USM_ATOMIC_HOST.name(),
    SushiSYCL::Runtime::K_ASPECT_USM_SHARED.name(),
    SushiSYCL::Runtime::K_ASPECT_USM_ATOMIC_SHARED.name(),
    SushiSYCL::Runtime::K_ASPECT_USM_SYSTEM.name(), SushiSYCL::Runtime::K_ASPECT_GRAPH.name(),
    SushiSYCL::Runtime::K_ASPECT_LIMITED_GRAPH.name()));
