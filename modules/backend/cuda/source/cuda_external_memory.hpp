/**************************************************************************/
/* cuda_external_memory.hpp                                               */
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
 * @file cuda_external_memory.hpp
 * @brief Declares the import of memory into CUDA.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/external_resources/external_memory.hpp>

#include "cuda_open_device.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Imports memory of Vulkan and maps it.
    class CudaExternalMemory final : public Runtime::ExternalMemoryCapability
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit CudaExternalMemory(std::shared_ptr<const CudaOpenDevice> device) noexcept;

            [[nodiscard]] Result<Runtime::ImportedMemory>
            import_memory(const Runtime::ExternalMemoryRequest& request) override;
            [[nodiscard]] Result<void*> map(Runtime::ImportedMemory memory,
                                            const Runtime::MemoryPart& part) override;
            Status unmap(void* address) override;
            Status release(Runtime::ImportedMemory memory) override;

        private:
            std::shared_ptr<const CudaOpenDevice> device_;
    };
} // namespace SushiSYCL::CudaBackend
