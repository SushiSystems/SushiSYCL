/**************************************************************************/
/* single_index.hpp                                                       */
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
 * @file single_index.hpp
 * @brief Declares the conversion an index has when it is of one dimension.
 * @author Mustafa Garip
 * @see modules/direct/launch_shapes/README.md
 */

#pragma once

namespace SushiSYCL
{
    /**
     * @brief Gives an index of one dimension a conversion to its number, and any other one nothing.
     *
     * A conversion function that is a template would not serve an array subscript.
     *
     * @tparam Derived The index, which inherits this class and has an `operator[]`.
     */
    template <typename Derived, int Dimensions, typename Number>
    class SingleIndex
    {
    };

    /// @brief Is the case of one dimension.
    template <typename Derived, typename Number>
    class SingleIndex<Derived, 1, Number>
    {
        public:
            /// @brief Returns the number of the one dimension.
            constexpr operator Number() const noexcept
            {
                return static_cast<const Derived&>(*this)[0];
            }
    };
} // namespace SushiSYCL
