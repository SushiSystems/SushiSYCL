/**************************************************************************/
/* importable_kinds.hpp                                                   */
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
 * @file importable_kinds.hpp
 * @brief Declares which objects of Vulkan a device of Level Zero imports.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/external_resources/external_memory_kind.hpp>
#include <SushiSYCL/external_resources/external_semaphore_kind.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Returns the kinds of memory @p device imports.
    [[nodiscard]] std::vector<Runtime::ExternalMemoryKind>
    importable_memory(const LevelZeroApi& api, void* device);

    /// @brief Returns the kinds of semaphores the devices of @p driver import, none without the
    /// extension.
    [[nodiscard]] std::vector<Runtime::ExternalSemaphoreKind>
    importable_semaphores(const LevelZeroApi& api, void* driver);
} // namespace SushiSYCL::LevelZeroBackend
