/**************************************************************************/
/* compile_driver_handles.cpp                                             */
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
 * @file compile_driver_handles.cpp
 * @brief Checks at compile time that the handles of a driver cannot be mixed up.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/driver_handles.hpp>

#include <type_traits>

using namespace SushiSYCL::GpuBackend;

static_assert(sizeof(StreamHandle) == sizeof(void*));
static_assert(!std::is_convertible_v<StreamHandle, EventHandle>);
static_assert(!std::is_convertible_v<ModuleHandle, FunctionHandle>);
