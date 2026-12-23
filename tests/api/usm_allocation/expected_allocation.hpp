/**************************************************************************/
/* expected_allocation.hpp                                                */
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
 * @file expected_allocation.hpp
 * @brief Declares the check of one allocation, which it frees.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#pragma once

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/usm_pointers.hpp>

/// @brief Expects @p pointer to be an allocation of @p kind aligned to @p alignment, and frees it.
inline void expect_allocation(void* pointer, std::size_t alignment, sycl::usm::alloc kind,
                              const sycl::queue& place)
{
    ASSERT_NE(pointer, nullptr);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(pointer) % alignment, 0U);
    EXPECT_EQ(sycl::get_pointer_type(pointer, place.get_context()), kind);
    sycl::free(pointer, place);
}
