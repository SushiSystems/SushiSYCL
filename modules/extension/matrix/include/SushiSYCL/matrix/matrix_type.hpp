/**************************************************************************/
/* matrix_type.hpp                                                        */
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
 * @file matrix_type.hpp
 * @brief Declares the element types a list of matrix products names.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::matrix
        {
            /// @brief Names the type of the elements of a matrix.
            enum class matrix_type
            {
                bf16,   /**< 16 bits with the exponent of `float`. */
                fp16,   /**< `half`. */
                tf32,   /**< `float` of which 19 bits count. */
                fp32,   /**< `float`. */
                fp64,   /**< `double`. */
                sint8,  /**< 8 bits with a sign. */
                sint16, /**< 16 bits with a sign. */
                sint32, /**< 32 bits with a sign. */
                sint64, /**< 64 bits with a sign. */
                uint8,  /**< 8 bits without a sign. */
                uint16, /**< 16 bits without a sign. */
                uint32, /**< 32 bits without a sign. */
                uint64, /**< 64 bits without a sign. */
            };
        } // namespace ext::oneapi::experimental::matrix
    } // namespace sushisycl_v0
} // namespace sycl
