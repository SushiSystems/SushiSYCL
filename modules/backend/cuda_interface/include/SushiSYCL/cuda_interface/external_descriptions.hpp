/**************************************************************************/
/* external_descriptions.hpp                                              */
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
 * @file external_descriptions.hpp
 * @brief Declares the structures by which CUDA and HIP take shared objects.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <array>

#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Holds an object of Windows, as the member `handle.win32` of a description.
    struct NtObject
    {
            void* handle = nullptr;     /**< handle */
            const void* name = nullptr; /**< name */
    };

    /// @brief Names a shared object, as the member `handle` of a description.
    union SharedObject
    {
            NtObject nt = {};    /**< win32 */
            int file_descriptor; /**< fd */
    };

    /// @brief Describes memory to import: `CUDA_EXTERNAL_MEMORY_HANDLE_DESC`.
    struct MemoryHandleDescription
    {
            int kind = 0;                        /**< type */
            SharedObject object;                 /**< handle */
            unsigned long long size = 0;         /**< size */
            unsigned flags = 0;                  /**< flags */
            std::array<unsigned, 16> reserved{}; /**< reserved */
    };

    /// @brief Describes a part to map: `CUDA_EXTERNAL_MEMORY_BUFFER_DESC`.
    struct MemoryPartDescription
    {
            unsigned long long offset = 0;       /**< offset */
            unsigned long long size = 0;         /**< size */
            unsigned flags = 0;                  /**< flags */
            std::array<unsigned, 16> reserved{}; /**< reserved */
    };

    /// @brief Describes a semaphore to import: `CUDA_EXTERNAL_SEMAPHORE_HANDLE_DESC`.
    struct SemaphoreHandleDescription
    {
            int kind = 0;                        /**< type */
            SharedObject object;                 /**< handle */
            unsigned flags = 0;                  /**< flags */
            std::array<unsigned, 16> reserved{}; /**< reserved */
    };

    /// @brief Describes a wait or a signal: `CUDA_EXTERNAL_SEMAPHORE_WAIT_PARAMS`, and
    /// `CUDA_EXTERNAL_SEMAPHORE_SIGNAL_PARAMS`, which has the used members in the same places.
    struct SemaphoreUse
    {
            unsigned long long value = 0;            /**< params.fence.value */
            std::array<unsigned, 16> other_params{}; /**< The rest of params */
            unsigned flags = 0;                      /**< flags */
            std::array<unsigned, 16> reserved{};     /**< reserved */
    };

    /// @brief Returns the description of the memory @p request names, or `Status::Unsupported` for
    /// a kind that is not Vulkan's.
    [[nodiscard]] Result<MemoryHandleDescription>
    describe_memory(const Runtime::ExternalMemoryRequest& request) noexcept;

    /// @brief Returns the description of the semaphore @p request names, or `Status::Unsupported`
    /// for a kind that is not Vulkan's.
    [[nodiscard]] Result<SemaphoreHandleDescription>
    describe_semaphore(const Runtime::ExternalSemaphoreRequest& request) noexcept;
} // namespace SushiSYCL::CudaInterface
