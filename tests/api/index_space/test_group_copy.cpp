/**************************************************************************/
/* test_group_copy.cpp                                                    */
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
 * @file test_group_copy.cpp
 * @brief Tests the copies between the memories of a work-group.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#include <SushiSYCL/index_space/group_copy.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <vector>

#include <SushiSYCL/atomics/address_space.hpp>

#include "api/nd_group.hpp"

namespace
{
    using sycl::access::address_space;

    /// @brief Is all a copy asks of a pointer.
    template <address_space Space>
    struct NamedPointer
    {
            static constexpr sycl::access::address_space address_space = Space;

            /// @brief Returns the address.
            [[nodiscard]] int* get() const
            {
                return address;
            }

            int* address; /**< Is what it points to. */
    };

    using LocalPointer = NamedPointer<sycl::access::address_space::local_space>;
    using GlobalPointer = NamedPointer<sycl::access::address_space::global_space>;
} // namespace

TEST(Small_GroupCopy, FetchesEveryThirdElementAndPutsThemBack)
{
    constexpr std::size_t K_COUNT = 100;
    std::vector<int> source(3 * K_COUNT);
    std::vector<int> local(K_COUNT, -1);
    std::vector<int> result(2 * K_COUNT, -1);
    for (std::size_t index = 0; index < source.size(); ++index)
    {
        source[index] = static_cast<int>(index);
    }
    const GlobalPointer from{source.data()};
    const LocalPointer middle{local.data()};
    const GlobalPointer to{result.data()};
    const auto seen =
        results_of_items(40,
                         [=](sycl::nd_item<1> item)
                         {
                             item.wait_for(item.async_work_group_copy(middle, from, K_COUNT, 3));
                             const int last = middle.get()[K_COUNT - 1];
                             item.get_group().async_work_group_copy(to, middle, K_COUNT, 2).wait();
                             return last;
                         });
    EXPECT_EQ(std::ranges::count(seen, 297), 40);
    EXPECT_EQ(result[2 * 57], 3 * 57);
    EXPECT_EQ(result[2 * 57 + 1], -1);
}
