/**************************************************************************/
/* external_resource_queries.hpp                                          */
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
 * @file external_resource_queries.hpp
 * @brief Declares what a device answers about the objects it takes from other interfaces.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

#include <cstdint>
#include <vector>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks for the numbers of the `ExternalMemoryKind` the device imports.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_EXTERNAL_MEMORY_KINDS{
        "external_memory_kinds"};

    /// @brief Asks for the numbers of the `ExternalSemaphoreKind` the device imports.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_EXTERNAL_SEMAPHORE_KINDS{
        "external_semaphore_kinds"};

    /// @brief Asks whether the device imports memory.
    inline constexpr DeviceQuery<bool> K_ASPECT_EXTERNAL_MEMORY{
        "aspect::ext_oneapi_external_memory_import"};

    /// @brief Asks whether the device imports semaphores.
    inline constexpr DeviceQuery<bool> K_ASPECT_EXTERNAL_SEMAPHORE{
        "aspect::ext_oneapi_external_semaphore_import"};
} // namespace SushiSYCL::Runtime
