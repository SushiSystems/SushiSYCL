/**************************************************************************/
/* compile_intel_device_queries.cpp                                       */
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
 * @file compile_intel_device_queries.cpp
 * @brief Checks that the questions have names of their own.
 * @author Mustafa Garip
 * @see tests/runtime/intel_device_info/README.md
 */

#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>

#include "distinct_names.hpp"

using namespace SushiSYCL::Runtime;

static_assert(are_distinct(K_PCI_ADDRESS.name(), K_PCI_DEVICE_ID.name(), K_DEVICE_UUID.name(),
                           K_FREE_MEMORY.name(), K_UNIT_WIDTH.name(), K_UNIT_THREADS.name(),
                           K_UNITS.name(), K_SUBSLICE_UNITS.name(), K_SLICE_SUBSLICES.name(),
                           K_SLICES.name(), K_MEMORY_CLOCK_RATE.name(),
                           K_MEMORY_BUS_WIDTH.name()));
