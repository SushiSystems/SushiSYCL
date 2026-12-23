/**************************************************************************/
/* test_memory_queries.cpp                                                */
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
 * @file test_memory_queries.cpp
 * @brief Checks what the host device says of its caches, local memory and atomic operations.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/memory_queries.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include <SushiSYCL/devices/device.hpp>

namespace
{
    /// @brief Asks the device of the host backend the question @p Question.
    template <typename Question>
    auto ask_the_host()
    {
        return sycl::device::get_devices(sycl::info::device_type::cpu).front().get_info<Question>();
    }
} // namespace

TEST(Medium_MemoryQueries, CallACacheWithoutASizeNone)
{
    namespace question = sycl::info::device;
    const bool is_known = ask_the_host<question::global_mem_cache_size>() != 0;
    EXPECT_EQ(ask_the_host<question::global_mem_cache_line_size>() != 0, is_known);
    EXPECT_EQ(ask_the_host<question::global_mem_cache_type>(),
              is_known ? sycl::info::global_mem_cache_type::read_write
                       : sycl::info::global_mem_cache_type::none);
}

TEST(Medium_MemoryQueries, FindLocalMemoryInTheMemoryOfTheHost)
{
    EXPECT_EQ(ask_the_host<sycl::info::device::local_mem_type>(),
              sycl::info::local_mem_type::global);
}

TEST(Medium_MemoryQueries, ListTheOrdersOfAtomicsAndFences)
{
    const std::vector<sycl::memory_order> every{
        sycl::memory_order::relaxed, sycl::memory_order::acquire, sycl::memory_order::release,
        sycl::memory_order::acq_rel, sycl::memory_order::seq_cst};
    EXPECT_TRUE(std::ranges::is_permutation(
        ask_the_host<sycl::info::device::atomic_memory_order_capabilities>(), every));
    EXPECT_TRUE(std::ranges::is_permutation(
        ask_the_host<sycl::info::device::atomic_fence_order_capabilities>(), every));
}

TEST(Medium_MemoryQueries, ListTheScopesOfAtomicsAndFences)
{
    const std::vector<sycl::memory_scope> every{
        sycl::memory_scope::work_item, sycl::memory_scope::sub_group,
        sycl::memory_scope::work_group, sycl::memory_scope::device, sycl::memory_scope::system};
    EXPECT_TRUE(std::ranges::is_permutation(
        ask_the_host<sycl::info::device::atomic_memory_scope_capabilities>(), every));
    EXPECT_TRUE(std::ranges::is_permutation(
        ask_the_host<sycl::info::device::atomic_fence_scope_capabilities>(), every));
}
