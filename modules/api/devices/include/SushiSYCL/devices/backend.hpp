/**************************************************************************/
/* backend.hpp                                                            */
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
 * @file backend.hpp
 * @brief Declares the names of the backends.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstdint>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Names the driver interface behind a device; a plugin without a name here still
        /// works.
        enum class backend : std::uint32_t
        {
            opencl = 1,                  /**< OpenCL. */
            ext_oneapi_level_zero = 2,   /**< Level Zero. */
            ext_oneapi_cuda = 3,         /**< CUDA. */
            ext_oneapi_hip = 4,          /**< HIP. */
            ext_sushisycl_host = 0x5359, /**< The CPU of the host, run by SushiSYCL itself. */
        };
    } // namespace sushisycl_v0
} // namespace sycl
