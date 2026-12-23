/**************************************************************************/
/* elem.hpp                                                               */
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
 * @file elem.hpp
 * @brief Declares the names of a vector's elements as numbers.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Numbers the elements of a vector by the names they have.
        struct elem
        {
                static constexpr int x = 0;
                static constexpr int y = 1;
                static constexpr int z = 2;
                static constexpr int w = 3;
                static constexpr int r = 0;
                static constexpr int g = 1;
                static constexpr int b = 2;
                static constexpr int a = 3;
                static constexpr int s0 = 0;
                static constexpr int s1 = 1;
                static constexpr int s2 = 2;
                static constexpr int s3 = 3;
                static constexpr int s4 = 4;
                static constexpr int s5 = 5;
                static constexpr int s6 = 6;
                static constexpr int s7 = 7;
                static constexpr int s8 = 8;
                static constexpr int s9 = 9;
                static constexpr int sA = 10;
                static constexpr int sB = 11;
                static constexpr int sC = 12;
                static constexpr int sD = 13;
                static constexpr int sE = 14;
                static constexpr int sF = 15;
        };
    } // namespace sushisycl_v0
} // namespace sycl
