/**************************************************************************/
/* level_zero_external_semaphores.hpp                                     */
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
 * @file level_zero_external_semaphores.hpp
 * @brief Declares the use of Vulkan's semaphores in the command lists of Level Zero.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstdint>
#include <memory>

#include <SushiSYCL/gpu_driver/external_semaphore_calls.hpp>

#include "level_zero_context.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Imports semaphores of Vulkan and gives command lists their waits and signals.
    /// @pre The driver has the extension for them.
    class LevelZeroExternalSemaphores final : public GpuBackend::ExternalSemaphoreCalls
    {
        public:
            /// @brief Imports for @p device of @p context.
            LevelZeroExternalSemaphores(std::shared_ptr<LevelZeroContext> context,
                                        void* device) noexcept;

            [[nodiscard]] Result<Runtime::ImportedSemaphore>
            import_semaphore(const Runtime::ExternalSemaphoreRequest& request) override;
            Status release(Runtime::ImportedSemaphore semaphore) override;
            Status wait(GpuBackend::StreamHandle stream, Runtime::ImportedSemaphore semaphore,
                        std::uint64_t value) override;
            Status signal(GpuBackend::StreamHandle stream, Runtime::ImportedSemaphore semaphore,
                          std::uint64_t value) override;

        private:
            std::shared_ptr<LevelZeroContext> context_;
            void* device_;
    };
} // namespace SushiSYCL::LevelZeroBackend
