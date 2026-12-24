/**************************************************************************/
/* bundle_state.hpp                                                       */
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
 * @file bundle_state.hpp
 * @brief Declares the forms the kernels of a bundle can be in.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Names the form of a bundle's kernels; every kernel here is `executable`.
        enum class bundle_state
        {
            input,     /**< They are to be compiled. */
            object,    /**< They are compiled and to be linked. */
            executable /**< They are ready to run. */
        };
    } // namespace sushisycl_v0
} // namespace sycl
