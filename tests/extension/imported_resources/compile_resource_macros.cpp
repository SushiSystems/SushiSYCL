/**************************************************************************/
/* compile_resource_macros.cpp                                            */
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
 * @file compile_resource_macros.cpp
 * @brief Holds the macros of the imported resources, with their header alone.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/resource_macros.hpp>

static_assert(SUSHISYCL_EXT_EXTERNAL_MEMORY == 1);
static_assert(SUSHISYCL_EXT_EXTERNAL_SEMAPHORE == 1);
