/**************************************************************************/
/* compile_external_memory_kind.cpp                                       */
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
 * @file compile_external_memory_kind.cpp
 * @brief Checks the numbers of the kinds of shared memory.
 * @author Mustafa Garip
 * @see tests/runtime/external_resources/README.md
 */

#include <SushiSYCL/external_resources/external_memory_kind.hpp>

using SushiSYCL::Runtime::ExternalMemoryKind;

static_assert(static_cast<int>(ExternalMemoryKind::FileDescriptor) == 0);
static_assert(static_cast<int>(ExternalMemoryKind::NtHandle) == 1);
static_assert(static_cast<int>(ExternalMemoryKind::D3d12Resource) == 2);
static_assert(static_cast<int>(ExternalMemoryKind::DmaBuffer) == 3);
static_assert(static_cast<int>(ExternalMemoryKind::D3d11Resource) == 4);
