/**************************************************************************/
/* importable_kinds.cpp                                                   */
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
 * @file importable_kinds.cpp
 * @brief Asks Level Zero which objects of Vulkan it imports.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "importable_kinds.hpp"

#include <cstdint>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include "driver_extensions.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    std::vector<Runtime::ExternalMemoryKind> importable_memory(const LevelZeroApi& api,
                                                               void* device)
    {
        ExternalMemoryProperties properties;
        static_cast<void>(api.device_get_external_memory(device, &properties));
        const Runtime::ExternalMemoryKind kind = GpuBackend::platform_memory_kind();
        const std::uint32_t flag =
            kind == Runtime::ExternalMemoryKind::NtHandle ? K_MEMORY_WIN32 : K_MEMORY_FD;
        if ((properties.imports & flag) == 0)
        {
            return {};
        }
        return {kind};
    }

    std::vector<Runtime::ExternalSemaphoreKind> importable_semaphores(const LevelZeroApi& api,
                                                                      void* driver)
    {
        const bool has_functions =
            api.device_import_semaphore != nullptr && api.device_release_semaphore != nullptr &&
            api.list_signal_semaphore != nullptr && api.list_wait_semaphore != nullptr;
        if (!has_functions || !has_extension(api, driver, K_SEMAPHORE_EXTENSION))
        {
            return {};
        }
        return {GpuBackend::platform_binary_kind(), GpuBackend::platform_timeline_kind()};
    }
} // namespace SushiSYCL::LevelZeroBackend
