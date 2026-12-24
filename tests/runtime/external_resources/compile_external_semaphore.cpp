/**************************************************************************/
/* compile_external_semaphore.cpp                                         */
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
 * @file compile_external_semaphore.cpp
 * @brief Checks the shape of the import of semaphores.
 * @author Mustafa Garip
 * @see tests/runtime/external_resources/README.md
 */

#include <SushiSYCL/external_resources/external_semaphore.hpp>

#include <type_traits>

using SushiSYCL::Runtime::ExternalSemaphoreCapability;

static_assert(std::is_abstract_v<ExternalSemaphoreCapability>);
static_assert(std::has_virtual_destructor_v<ExternalSemaphoreCapability>);
static_assert(ExternalSemaphoreCapability::K_CAPABILITY_NAME == "external_semaphore");
