/**************************************************************************/
/* compile_sycl.cpp                                                       */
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
 * @file compile_sycl.cpp
 * @brief Holds that <sycl/sycl.hpp> alone defines the macros of the extensions.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

static_assert(SYCL_EXT_INTEL_DEVICE_INFO == 5);
static_assert(SYCL_EXT_ONEAPI_DEVICE_ARCHITECTURE == 1);
static_assert(SYCL_EXT_ONEAPI_ENQUEUE_BARRIER == 1);
static_assert(SYCL_EXT_ONEAPI_FORWARD_PROGRESS == 1);
static_assert(SYCL_EXT_ONEAPI_LOCAL_MEMORY == 1);
static_assert(SYCL_EXT_ONEAPI_PEER_ACCESS == 1);
static_assert(SUSHISYCL_EXT_EXTERNAL_MEMORY == 1);
static_assert(SUSHISYCL_EXT_EXTERNAL_SEMAPHORE == 1);
static_assert(SUSHISYCL_EXT_GRAPH == 1);
