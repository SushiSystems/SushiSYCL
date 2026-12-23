/**************************************************************************/
/* test_host_atomics.cpp                                                  */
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
 * @file test_host_atomics.cpp
 * @brief Tests the atomic operations of the host.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#include <SushiSYCL/target_host/host_atomics.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <vector>

#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/memory_space.hpp>

using SushiSYCL::AtomicAccess;
using SushiSYCL::MemoryOrder;
using SushiSYCL::TargetHost::HostAtomics;

namespace
{
    constexpr AtomicAccess K_ACCESS{MemoryOrder::AcquireRelease, SushiSYCL::MemoryScope::Device,
                                    SushiSYCL::MemorySpace::Global};

    /// @brief Calls @p change 10,000 times on each of four threads.
    template <typename Change>
    void change_from_threads(const Change& change)
    {
        std::vector<std::jthread> threads;
        for (int thread = 0; thread < 4; ++thread)
        {
            threads.emplace_back(
                [&change, thread]
                {
                    for (int step = 0; step < 10000; ++step)
                    {
                        change(thread * 10000 + step);
                    }
                });
        }
    }
} // namespace

TEST(Small_HostAtomics, ReportTheValueThatWasThereWhenAnExchangeFails)
{
    int number = 5;
    int expected = 4;
    EXPECT_FALSE(
        HostAtomics::atomic_compare_exchange(&number, expected, 9, K_ACCESS, MemoryOrder::Relaxed));
    EXPECT_EQ(expected, 5);
    EXPECT_TRUE(
        HostAtomics::atomic_compare_exchange(&number, expected, 9, K_ACCESS, MemoryOrder::Relaxed));
    EXPECT_EQ(number, 9);
}

TEST(Small_HostAtomics, MoveAPointerByBytes)
{
    int numbers[4] = {};
    int* pointer = numbers;
    EXPECT_EQ(HostAtomics::atomic_add(&pointer, std::ptrdiff_t{3 * sizeof(int)}, K_ACCESS),
              &numbers[0]);
    EXPECT_EQ(pointer, &numbers[3]);
}

TEST(Medium_HostAtomics, LoseNoSumOfFourThreads)
{
    long long whole = 0;
    float real = 0.0F;
    change_from_threads(
        [&](int)
        {
            HostAtomics::atomic_add(&whole, 1LL, K_ACCESS);
            HostAtomics::atomic_add(&real, 1.0F, K_ACCESS);
        });
    EXPECT_EQ(whole, 40000);
    EXPECT_EQ(real, 40000.0F);
}

TEST(Medium_HostAtomics, KeepTheExtremesOfFourThreads)
{
    double smallest = 1e9;
    int largest = -1;
    change_from_threads(
        [&](int number)
        {
            HostAtomics::atomic_min(&smallest, static_cast<double>(number), K_ACCESS);
            HostAtomics::atomic_max(&largest, number, K_ACCESS);
        });
    EXPECT_EQ(smallest, 0.0);
    EXPECT_EQ(largest, 39999);
}
