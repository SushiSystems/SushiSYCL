/**************************************************************************/
/* level_zero_external_memory.hpp                                         */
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
 * @file level_zero_external_memory.hpp
 * @brief Declares the import of memory into Level Zero.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/external_resources/external_memory.hpp>

#include "level_zero_context.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Imports memory of Vulkan, which has an address from the import on.
    class LevelZeroExternalMemory final : public Runtime::ExternalMemoryCapability
    {
        public:
            /// @brief Imports for @p device of @p context.
            LevelZeroExternalMemory(std::shared_ptr<LevelZeroContext> context,
                                    void* device) noexcept;

            [[nodiscard]] Result<Runtime::ImportedMemory>
            import_memory(const Runtime::ExternalMemoryRequest& request) override;
            [[nodiscard]] Result<void*> map(Runtime::ImportedMemory memory,
                                            const Runtime::MemoryPart& part) override;
            Status unmap(void* address) override;
            Status release(Runtime::ImportedMemory memory) override;

        private:
            std::shared_ptr<LevelZeroContext> context_;
            void* device_;
    };
} // namespace SushiSYCL::LevelZeroBackend
