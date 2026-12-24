/**************************************************************************/
/* cuda_addresses.hpp                                                     */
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
 * @file cuda_addresses.hpp
 * @brief Writes pointers as CUDA's driver takes them.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/cuda/driver_api.hpp>

namespace SushiSYCL::CudaBackend
{
    /// @brief Returns @p pointer as an address of the driver.
    inline CudaAddress address_of(const void* pointer) noexcept
    {
        return static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(pointer));
    }

    /// @brief Returns @p address as a pointer.
    inline void* pointer_of(CudaAddress address) noexcept
    {
        return reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
    }

    /// @brief Returns where @p pointer lies: memory the driver does not know is the host's.
    /// @pre The context of the device is current.
    inline unsigned memory_type_of(const CudaApi& api, const void* pointer) noexcept
    {
        unsigned type = K_MEMORY_HOST;
        const int error =
            api.pointer_get_attribute(&type, K_POINTER_MEMORY_TYPE, address_of(pointer));
        return error == 0 ? type : K_MEMORY_HOST;
    }
} // namespace SushiSYCL::CudaBackend
