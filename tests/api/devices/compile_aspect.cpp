/**************************************************************************/
/* compile_aspect.cpp                                                     */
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
 * @file compile_aspect.cpp
 * @brief Checks at compile time that the questions follow the order of the aspects.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/aspect.hpp>

#include <string_view>

using SushiSYCL::Api::K_ASPECT_QUERIES;

namespace
{
    /// @brief Returns the question of @p feature.
    constexpr std::string_view question_of(sycl::aspect feature)
    {
        return K_ASPECT_QUERIES[static_cast<unsigned int>(feature)];
    }
} // namespace

static_assert(question_of(sycl::aspect::cpu) == "aspect::cpu");
static_assert(question_of(sycl::aspect::fp64) == "aspect::fp64");
static_assert(question_of(sycl::aspect::usm_shared_allocations) ==
              "aspect::usm_shared_allocations");
static_assert(question_of(sycl::aspect::usm_system_allocations) ==
              "aspect::usm_system_allocations");
static_assert(question_of(sycl::aspect::ext_intel_gpu_eu_count_per_subslice) ==
              "aspect::ext_intel_gpu_eu_count_per_subslice");
static_assert(question_of(sycl::aspect::ext_intel_device_id) == "aspect::ext_intel_device_id");
static_assert(question_of(sycl::aspect::ext_intel_memory_bus_width) ==
              "aspect::ext_intel_memory_bus_width");
static_assert(question_of(sycl::aspect::ext_oneapi_external_semaphore_import) ==
              "aspect::ext_oneapi_external_semaphore_import");
static_assert(question_of(sycl::aspect::ext_oneapi_limited_graph) ==
              "aspect::ext_oneapi_limited_graph");
