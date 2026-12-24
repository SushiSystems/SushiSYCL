/**************************************************************************/
/* gpu_external_semaphores.hpp                                            */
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
 * @file gpu_external_semaphores.hpp
 * @brief Declares the imported semaphores of a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/gpu_driver/external_semaphore_calls.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Gives the streams of a GPU the waits and signals of its driver.
    class GpuExternalSemaphores final : public Runtime::ExternalSemaphoreCapability
    {
        public:
            /// @brief Calls @p calls.
            explicit GpuExternalSemaphores(ExternalSemaphoreCalls& calls) noexcept;

            [[nodiscard]] Result<Runtime::ImportedSemaphore>
            import_semaphore(const Runtime::ExternalSemaphoreRequest& request) override;
            Status release(Runtime::ImportedSemaphore semaphore) override;
            Status wait(Runtime::Stream& stream, Runtime::ImportedSemaphore semaphore,
                        std::uint64_t value) override;
            Status signal(Runtime::Stream& stream, Runtime::ImportedSemaphore semaphore,
                          std::uint64_t value) override;

        private:
            ExternalSemaphoreCalls& calls_;
    };
} // namespace SushiSYCL::GpuBackend
