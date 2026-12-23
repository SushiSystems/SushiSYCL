/**************************************************************************/
/* compile_memory_id.cpp                                                  */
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
 * @file compile_memory_id.cpp
 * @brief Checks at compile time which memories belong to devices.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/memory_id.hpp>

using namespace SushiSYCL::Api;

static_assert(!is_device_memory(K_HOST_MEMORY) && !is_device_memory(K_READ_ONLY_MEMORY));
static_assert(is_device_memory(K_FIRST_DEVICE_MEMORY));
static_assert(is_device_memory(K_FIRST_DEVICE_MEMORY + 1));
static_assert(K_HOST_MEMORY < K_READ_ONLY_MEMORY && K_READ_ONLY_MEMORY < K_FIRST_DEVICE_MEMORY);
