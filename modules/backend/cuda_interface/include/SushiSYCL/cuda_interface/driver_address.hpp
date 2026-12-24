/**************************************************************************/
/* driver_address.hpp                                                     */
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
 * @file driver_address.hpp
 * @brief Turns pointers into addresses of a driver and back.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

namespace SushiSYCL::CudaInterface
{
    /// @brief Returns @p pointer as an address of the driver, which is a number or a pointer too.
    template <typename Address>
    [[nodiscard]] Address address_of(const void* pointer) noexcept
    {
        if constexpr (std::is_pointer_v<Address>)
        {
            return const_cast<Address>(pointer);
        }
        else
        {
            return static_cast<Address>(reinterpret_cast<std::uintptr_t>(pointer));
        }
    }

    /// @brief Returns the address @p address of the driver as a pointer.
    template <typename Address>
    [[nodiscard]] void* pointer_of(Address address) noexcept
    {
        if constexpr (std::is_pointer_v<Address>)
        {
            return address;
        }
        else
        {
            return reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
        }
    }
} // namespace SushiSYCL::CudaInterface
