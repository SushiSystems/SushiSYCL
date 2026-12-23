/**************************************************************************/
/* compile_queue_properties.cpp                                           */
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
 * @file compile_queue_properties.cpp
 * @brief Checks at compile time which objects take the properties of a queue.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue_properties.hpp>

#include <SushiSYCL/queues/queue.hpp>

static_assert(sycl::is_property_v<sycl::property::queue::in_order>);
static_assert(sycl::is_property_of_v<sycl::property::queue::in_order, sycl::queue>);
static_assert(!sycl::is_property_of_v<sycl::property::queue::in_order, sycl::context>);
static_assert(sycl::is_property_v<sycl::property::queue::enable_profiling>);
static_assert(sycl::is_property_of_v<sycl::property::queue::enable_profiling, sycl::queue>);
