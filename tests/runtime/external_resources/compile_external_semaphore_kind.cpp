/**************************************************************************/
/* compile_external_semaphore_kind.cpp                                    */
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
 * @file compile_external_semaphore_kind.cpp
 * @brief Checks the kinds of shared semaphores and which of them count.
 * @author Mustafa Garip
 * @see tests/runtime/external_resources/README.md
 */

#include <SushiSYCL/external_resources/external_semaphore_kind.hpp>

using SushiSYCL::Runtime::counts;
using SushiSYCL::Runtime::ExternalSemaphoreKind;

static_assert(static_cast<int>(ExternalSemaphoreKind::FileDescriptor) == 0);
static_assert(static_cast<int>(ExternalSemaphoreKind::NtHandle) == 1);
static_assert(static_cast<int>(ExternalSemaphoreKind::D3d12Fence) == 2);
static_assert(static_cast<int>(ExternalSemaphoreKind::TimelineFileDescriptor) == 3);
static_assert(static_cast<int>(ExternalSemaphoreKind::TimelineNtHandle) == 4);
static_assert(static_cast<int>(ExternalSemaphoreKind::D3d11Fence) == 5);

static_assert(!counts(ExternalSemaphoreKind::FileDescriptor));
static_assert(!counts(ExternalSemaphoreKind::NtHandle));
static_assert(counts(ExternalSemaphoreKind::D3d12Fence));
static_assert(counts(ExternalSemaphoreKind::TimelineFileDescriptor));
static_assert(counts(ExternalSemaphoreKind::TimelineNtHandle));
static_assert(counts(ExternalSemaphoreKind::D3d11Fence));
