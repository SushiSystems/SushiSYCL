/**************************************************************************/
/* forward_progress_guarantee.hpp                                         */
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
 * @file forward_progress_guarantee.hpp
 * @brief Declares the three promises of C++ about the progress of threads.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names how surely a thread of execution goes on.
            enum class forward_progress_guarantee
            {
                concurrent,     /**< It starts and goes on. */
                parallel,       /**< It goes on once it has started. */
                weakly_parallel /**< It may stand still as long as others run. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
