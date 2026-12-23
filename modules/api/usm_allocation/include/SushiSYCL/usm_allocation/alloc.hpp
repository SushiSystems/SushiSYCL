/**************************************************************************/
/* alloc.hpp                                                              */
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
 * @file alloc.hpp
 * @brief Declares the kinds of USM.
 * @author Mustafa Garip
 * @see modules/api/usm_allocation/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace usm
        {
            /// @brief Names the kind of an allocation.
            enum class alloc : unsigned int
            {
                host,    /**< It lives on the host, and the devices reach it there. */
                device,  /**< It lives on the device, and only the device reaches it. */
                shared,  /**< It moves between the two, and both reach it. */
                unknown, /**< The pointer belongs to no allocation of the context. */
            };
        } // namespace usm
    } // namespace sushisycl_v0
} // namespace sycl
