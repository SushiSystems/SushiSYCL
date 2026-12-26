/**************************************************************************/
/* compile_intel_aspects.cpp                                              */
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
 * @file compile_intel_aspects.cpp
 * @brief Checks that the aspects have names of their own.
 * @author Mustafa Garip
 * @see tests/runtime/intel_device_info/README.md
 */

#include <SushiSYCL/intel_device_info/intel_aspects.hpp>

#include "distinct_names.hpp"

using namespace SushiSYCL::Runtime;

static_assert(are_distinct(K_ASPECT_PCI_ADDRESS.name(), K_ASPECT_PCI_DEVICE_ID.name(),
                           K_ASPECT_DEVICE_UUID.name(), K_ASPECT_FREE_MEMORY.name(),
                           K_ASPECT_UNIT_WIDTH.name(), K_ASPECT_UNIT_THREADS.name(),
                           K_ASPECT_UNITS.name(), K_ASPECT_SUBSLICE_UNITS.name(),
                           K_ASPECT_SLICE_SUBSLICES.name(), K_ASPECT_SLICES.name(),
                           K_ASPECT_MEMORY_CLOCK_RATE.name(),
                           K_ASPECT_MEMORY_BUS_WIDTH.name()));
