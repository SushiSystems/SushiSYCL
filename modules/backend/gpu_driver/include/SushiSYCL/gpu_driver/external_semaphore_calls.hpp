/**************************************************************************/
/* external_semaphore_calls.hpp                                           */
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
 * @file external_semaphore_calls.hpp
 * @brief Declares what a driver does with semaphores of another interface of the GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Does for a stream of the driver what `ExternalSemaphoreCapability` does for one of the
    /// runtime; any thread may call it.
    class ExternalSemaphoreCalls
    {
        public:
            virtual ~ExternalSemaphoreCalls() = default;

            /// @brief Imports the semaphore @p request names.
            [[nodiscard]] virtual Result<Runtime::ImportedSemaphore>
            import_semaphore(const Runtime::ExternalSemaphoreRequest& request) = 0;

            /// @brief Gives @p semaphore back.
            virtual Status release(Runtime::ImportedSemaphore semaphore) = 0;

            /// @brief Holds the commands that follow in @p stream until @p semaphore reaches
            /// @p value.
            virtual Status wait(StreamHandle stream, Runtime::ImportedSemaphore semaphore,
                                std::uint64_t value) = 0;

            /// @brief Sets @p semaphore to @p value behind the commands of @p stream.
            virtual Status signal(StreamHandle stream, Runtime::ImportedSemaphore semaphore,
                                  std::uint64_t value) = 0;
    };
} // namespace SushiSYCL::GpuBackend
