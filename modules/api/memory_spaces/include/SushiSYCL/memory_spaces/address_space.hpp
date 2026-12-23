/**************************************************************************/
/* address_space.hpp                                                      */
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
 * @file address_space.hpp
 * @brief Declares the names of the memory a pointer points to.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstdint>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace access
        {
            /// @brief Names the memory a pointer points to.
            enum class address_space : std::uint32_t
            {
                global_space,  /**< The memory of the device. */
                local_space,   /**< The memory a work-group shares. */
                private_space, /**< The memory of one work-item. */
                generic_space, /**< Any of the above. */
            };

            /// @brief Says whether a pointer's type names the memory; on every target here the type is
            /// a plain pointer.
            enum class decorated : std::uint32_t
            {
                no,     /**< It does not. */
                yes,    /**< It may. */
                legacy, /**< It may, as in SYCL 1.2.1. */
            };
        } // namespace access
    } // namespace sushisycl_v0
} // namespace sycl
