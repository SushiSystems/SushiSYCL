/**************************************************************************/
/* shared_vector.hpp                                                      */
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
 * @file shared_vector.hpp
 * @brief Provides elements the host and the kernels of a queue both reach.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/usm_allocation/usm_allocator.hpp>

/// @brief Holds elements in shared memory.
template <typename T>
using SharedVector = std::vector<T, sycl::usm_allocator<T, sycl::usm::alloc::shared>>;

/// @brief Returns @p count elements equal to @p value for the kernels of @p queue.
template <typename T>
[[nodiscard]] SharedVector<T> shared_vector(const sycl::queue& queue, std::size_t count,
                                            const T& value)
{
    return SharedVector<T>(count, value, sycl::usm_allocator<T, sycl::usm::alloc::shared>(queue));
}

/// @brief Returns a copy of @p elements that compares with a plain vector.
template <typename T>
[[nodiscard]] std::vector<T> on_host(const SharedVector<T>& elements)
{
    return std::vector<T>(elements.begin(), elements.end());
}
