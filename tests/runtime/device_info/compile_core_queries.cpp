/**************************************************************************/
/* compile_core_queries.cpp                                               */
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
 * @file compile_core_queries.cpp
 * @brief Checks at compile time that every query of SYCL 2020 has a name of its own.
 * @author Mustafa Garip
 * @see tests/runtime/device_info/README.md
 */

#include <SushiSYCL/device_info/core_queries.hpp>

#include "distinct_names.hpp"

static_assert(are_distinct(
    SushiSYCL::Runtime::K_DEVICE_KIND.name(), SushiSYCL::Runtime::K_DEVICE_NAME.name(),
    SushiSYCL::Runtime::K_DEVICE_VENDOR.name(), SushiSYCL::Runtime::K_DRIVER_VERSION.name(),
    SushiSYCL::Runtime::K_MAX_COMPUTE_UNITS.name(), SushiSYCL::Runtime::K_ADDRESS_BITS.name(),
    SushiSYCL::Runtime::K_MAX_CLOCK_FREQUENCY.name(),
    SushiSYCL::Runtime::K_GLOBAL_MEMORY_SIZE.name(),
    SushiSYCL::Runtime::K_MAX_ALLOCATION_SIZE.name(), SushiSYCL::Runtime::K_TIMER_RESOLUTION.name(),
    SushiSYCL::Runtime::K_MAX_WORK_GROUP_SIZE.name(),
    SushiSYCL::Runtime::K_MAX_WORK_ITEM_SIZES.name(), SushiSYCL::Runtime::K_MAX_SUB_GROUPS.name(),
    SushiSYCL::Runtime::K_SUB_GROUP_SIZES.name(), SushiSYCL::Runtime::K_LOCAL_MEMORY_SIZE.name(),
    SushiSYCL::Runtime::K_HOST_UNIFIED_MEMORY.name(), SushiSYCL::Runtime::K_VENDOR_ID.name(),
    SushiSYCL::Runtime::K_DEVICE_VERSION.name(), SushiSYCL::Runtime::K_CACHE_SIZE.name(),
    SushiSYCL::Runtime::K_CACHE_LINE_SIZE.name(), SushiSYCL::Runtime::K_HAS_OWN_LOCAL_MEMORY.name(),
    SushiSYCL::Runtime::K_ATOMIC_ORDERS.name(), SushiSYCL::Runtime::K_FENCE_ORDERS.name(),
    SushiSYCL::Runtime::K_ATOMIC_SCOPES.name(), SushiSYCL::Runtime::K_FENCE_SCOPES.name(),
    SushiSYCL::Runtime::K_RANGE_GROUP_SIZE.name(), SushiSYCL::Runtime::K_RANGE_GROUP_COUNT.name(),
    SushiSYCL::Runtime::K_MAX_KERNEL_OBJECT_SIZE.name(),
    SushiSYCL::Runtime::K_CORRECTS_MEMORY_ERRORS.name()));
