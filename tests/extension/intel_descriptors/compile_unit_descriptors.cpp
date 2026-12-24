/**************************************************************************/
/* compile_unit_descriptors.cpp                                           */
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
 * @file compile_unit_descriptors.cpp
 * @brief Checks that the descriptors ask by the runtime's names.
 * @author Mustafa Garip
 * @see tests/extension/intel_descriptors/README.md
 */

#include <SushiSYCL/intel_descriptors/unit_descriptors.hpp>

#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>

namespace descriptors = sycl::ext::intel::info::device;
using namespace SushiSYCL::Runtime;

static_assert(K_UNIT_WIDTH.name() == descriptors::gpu_eu_simd_width::K_QUERY);
static_assert(K_UNITS.name() == descriptors::gpu_eu_count::K_QUERY);
static_assert(K_SLICES.name() == descriptors::gpu_slices::K_QUERY);
static_assert(K_SLICE_SUBSLICES.name() == descriptors::gpu_subslices_per_slice::K_QUERY);
static_assert(K_SUBSLICE_UNITS.name() == descriptors::gpu_eu_count_per_subslice::K_QUERY);
static_assert(K_UNIT_THREADS.name() == descriptors::gpu_hw_threads_per_eu::K_QUERY);
