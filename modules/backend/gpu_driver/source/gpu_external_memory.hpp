/**************************************************************************/
/* gpu_external_memory.hpp                                                */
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
 * @file gpu_external_memory.hpp
 * @brief Declares the imported memory of a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/external_resources/external_memory.hpp>

#include "gpu_allocations.hpp"

namespace SushiSYCL::GpuBackend
{
    /// @brief Imports through the driver and tells mapped memory as USM of the device.
    class GpuExternalMemory final : public Runtime::ExternalMemoryCapability
    {
        public:
            /// @brief Calls @p driver and keeps what is mapped in @p allocations.
            GpuExternalMemory(Runtime::ExternalMemoryCapability& driver,
                              GpuAllocations& allocations) noexcept;

            [[nodiscard]] Result<Runtime::ImportedMemory>
            import_memory(const Runtime::ExternalMemoryRequest& request) override;
            [[nodiscard]] Result<void*> map(Runtime::ImportedMemory memory,
                                            const Runtime::MemoryPart& part) override;
            Status unmap(void* address) override;
            Status release(Runtime::ImportedMemory memory) override;

        private:
            Runtime::ExternalMemoryCapability& driver_;
            GpuAllocations& allocations_;
    };
} // namespace SushiSYCL::GpuBackend
