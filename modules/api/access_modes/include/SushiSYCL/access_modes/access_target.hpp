/**************************************************************************/
/* access_target.hpp                                                      */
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
 * @file access_target.hpp
 * @brief Says where an accessor is used.
 * @author Mustafa Garip
 * @see modules/api/access_modes/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Says who uses the data of an accessor.
        enum class target
        {
            device,    /**< A kernel or a copy on the device of the queue. */
            host_task, /**< A host task. */
        };

        namespace access
        {
            /// @brief Is the name of SYCL 1.2.1.
            using target = sycl::target;

            /// @brief Is a template argument of accessors that says nothing any more.
            enum class placeholder
            {
                false_t, /**< Is the default. */
                true_t,  /**< Means the same. */
            };
        } // namespace access
    } // namespace sushisycl_v0
} // namespace sycl
