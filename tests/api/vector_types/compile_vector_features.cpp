/**************************************************************************/
/* compile_vector_features.cpp                                            */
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
 * @file compile_vector_features.cpp
 * @brief Checks that the features add no byte to a vector.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/vector_features.hpp>

#include <type_traits>

#include <SushiSYCL/vector_types/vec.hpp>

namespace VectorFeaturesChecks
{
    using sycl::vec;

    static_assert(sizeof(vec<char, 1>) == 1 && sizeof(vec<char, 16>) == 16);
    static_assert(sizeof(vec<double, 8>) == 64);
    static_assert(std::is_empty_v<SushiSYCL::Api::VectorFeatures<vec<int, 4>, int, 4>>);
} // namespace VectorFeaturesChecks
