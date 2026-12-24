/**************************************************************************/
/* test_programs.cpp                                                      */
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
 * @file test_programs.cpp
 * @brief Tests programs that include `sycl/sycl.hpp` alone, as a user's do.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/sycl.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <utility>
#include <vector>

#include "language_mode.hpp"

static_assert(SYCL_LANGUAGE_VERSION == 202012L);

/// @brief Names the kernel that adds.
class AddVectors;

TEST(Medium_Sycl, SY_IN_MODE(AddsTwoVectorsInDeviceMemory))
{
    constexpr std::size_t K_COUNT = 10000;
    sycl::queue queue;
    int* const left = sycl::malloc_device<int>(K_COUNT, queue);
    int* const right = sycl::malloc_device<int>(K_COUNT, queue);
    int* const sums = sycl::malloc_host<int>(K_COUNT, queue);
    const sycl::event counted = queue.parallel_for(K_COUNT,
                                                   [=](sycl::id<1> index)
                                                   {
                                                       left[index] = static_cast<int>(index[0]);
                                                   });
    const sycl::event filled = queue.fill(right, 5, K_COUNT);
    queue
        .submit(
            [&](sycl::handler& group)
            {
                group.depends_on({counted, filled});
                group.parallel_for<AddVectors>(sycl::range<1>(K_COUNT),
                                               [=](sycl::item<1> item)
                                               {
                                                   sums[item] = left[item] + right[item];
                                               });
            })
        .wait_and_throw();
    EXPECT_EQ(sums[0], 5);
    EXPECT_EQ(sums[K_COUNT - 1], static_cast<int>(K_COUNT) + 4);
    sycl::free(left, queue);
    sycl::free(right, queue);
    sycl::free(sums, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(TransposesABlockInLocalMemory))
{
    constexpr std::size_t K_BLOCK = 8;
    constexpr std::size_t K_SIZE = 64;
    sycl::queue queue;
    int* const numbers = sycl::malloc_shared<int>(K_SIZE * K_SIZE, queue);
    int* const transposed = sycl::malloc_shared<int>(K_SIZE * K_SIZE, queue);
    queue
        .parallel_for(sycl::range<1>(K_SIZE * K_SIZE),
                      [=](sycl::id<1> index)
                      {
                          numbers[index] = static_cast<int>(index[0]);
                      })
        .wait();
    queue
        .submit(
            [&](sycl::handler& group)
            {
                const sycl::local_accessor<int, 2> block({K_BLOCK, K_BLOCK}, group);
                group.parallel_for(sycl::nd_range<2>({K_SIZE, K_SIZE}, {K_BLOCK, K_BLOCK}),
                                   [=](sycl::nd_item<2> item)
                                   {
                                       const std::size_t row = item.get_global_id(0);
                                       const std::size_t column = item.get_global_id(1);
                                       block[item.get_local_id(1)][item.get_local_id(0)] =
                                           numbers[row * K_SIZE + column];
                                       sycl::group_barrier(item.get_group());
                                       const std::size_t to =
                                           item.get_group(1) * K_BLOCK + item.get_local_id(0);
                                       const std::size_t at =
                                           item.get_group(0) * K_BLOCK + item.get_local_id(1);
                                       transposed[to * K_SIZE + at] = block[item.get_local_id()];
                                   });
            })
        .wait_and_throw();
    int mistakes = 0;
    for (std::size_t row = 0; row < K_SIZE; ++row)
    {
        for (std::size_t column = 0; column < K_SIZE; ++column)
        {
            mistakes += transposed[row * K_SIZE + column] == numbers[column * K_SIZE + row] ? 0 : 1;
        }
    }
    EXPECT_EQ(mistakes, 0);
    sycl::free(numbers, queue);
    sycl::free(transposed, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(MultipliesTwoMatrices))
{
    constexpr std::size_t K_SIZE = 32;
    sycl::queue queue{sycl::property::queue::in_order{}};
    float* const left = sycl::malloc_shared<float>(K_SIZE * K_SIZE, queue);
    float* const right = sycl::malloc_shared<float>(K_SIZE * K_SIZE, queue);
    float* const product = sycl::malloc_shared<float>(K_SIZE * K_SIZE, queue);
    const sycl::range<2> extent(K_SIZE, K_SIZE);
    queue.parallel_for(extent,
                       [=](sycl::item<2> item)
                       {
                           left[item.get_linear_id()] = static_cast<float>(item[0]);
                           right[item.get_linear_id()] = static_cast<float>(item[1]);
                       });
    queue.parallel_for(extent,
                       [=](sycl::id<2> place)
                       {
                           float sum = 0.0F;
                           for (std::size_t middle = 0; middle < K_SIZE; ++middle)
                           {
                               sum += left[place[0] * K_SIZE + middle] *
                                      right[middle * K_SIZE + place[1]];
                           }
                           product[place[0] * K_SIZE + place[1]] = sum;
                       });
    queue.wait_and_throw();
    EXPECT_EQ(product[1 * K_SIZE + 1], 32.0F);
    EXPECT_EQ(product[3 * K_SIZE + 5], 3.0F * 5.0F * 32.0F);
    sycl::free(left, queue);
    sycl::free(right, queue);
    sycl::free(product, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(CountsWithAtomicsAndScansTheCounts))
{
    constexpr std::size_t K_COUNT = 4096;
    constexpr std::size_t K_BINS = 64;
    sycl::queue queue{sycl::property::queue::in_order{}};
    unsigned int* const counts = sycl::malloc_shared<unsigned int>(K_BINS, queue);
    unsigned int* const starts = sycl::malloc_shared<unsigned int>(K_BINS, queue);
    queue.fill(counts, 0U, K_BINS);
    queue.parallel_for(
        sycl::range<1>(K_COUNT),
        [=](sycl::id<1> index)
        {
            sycl::atomic_ref<unsigned int, sycl::memory_order::relaxed, sycl::memory_scope::device,
                             sycl::access::address_space::global_space>
                bin(counts[index[0] * index[0] % K_BINS]);
            bin.fetch_add(1U);
        });
    queue.submit(
        [&](sycl::handler& group)
        {
            const sycl::local_accessor<unsigned int> copy(K_BINS, group);
            group.parallel_for(
                sycl::nd_range<1>(16, 16),
                [=](sycl::nd_item<1> item)
                {
                    const sycl::decorated_global_ptr<unsigned int> from(counts);
                    item.wait_for(item.async_work_group_copy(
                        copy.get_multi_ptr<sycl::access::decorated::yes>(), from, K_BINS));
                    const unsigned int* const first = copy.get_pointer();
                    sycl::joint_exclusive_scan(item.get_group(), first, first + K_BINS, starts,
                                               sycl::plus<>());
                });
        });
    queue.wait_and_throw();
    unsigned int counted[K_BINS] = {};
    for (std::size_t index = 0; index < K_COUNT; ++index)
    {
        ++counted[index * index % K_BINS];
    }
    unsigned int start = 0;
    int mistakes = 0;
    for (std::size_t bin = 0; bin < K_BINS; ++bin)
    {
        mistakes += counts[bin] == counted[bin] && starts[bin] == start ? 0 : 1;
        start += counted[bin];
    }
    EXPECT_EQ(mistakes, 0);
    sycl::free(counts, queue);
    sycl::free(starts, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(ChecksEachStepOfALoopOnTheHost))
{
    constexpr std::size_t K_COUNT = 1000;
    sycl::queue queue{sycl::property::queue::in_order{}};
    float* const values = sycl::malloc_shared<float>(K_COUNT, queue);
    float* const change = sycl::malloc_shared<float>(1, queue);
    std::vector<float> changes;
    queue.fill(values, 16.0F, K_COUNT);
    for (int step = 0; step < 3; ++step)
    {
        queue.parallel_for(sycl::range<1>(K_COUNT),
                           sycl::reduction(change, sycl::maximum<>(),
                                           sycl::property::reduction::initialize_to_identity{}),
                           [=](sycl::id<1> index, auto& largest)
                           {
                               const float next = values[index] / 2;
                               largest.combine(values[index] - next);
                               values[index] = next;
                           });
        queue.submit(
            [&](sycl::handler& group)
            {
                group.host_task(
                    [&changes, change]
                    {
                        changes.push_back(*change);
                    });
            });
    }
    queue.wait_and_throw();
    EXPECT_EQ(changes, (std::vector<float>{8.0F, 4.0F, 2.0F}));
    sycl::free(values, queue);
    sycl::free(change, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(ReducesTwoVectorsToTheirProductAndMaximum))
{
    constexpr std::size_t K_COUNT = 3000;
    sycl::queue queue{sycl::property::queue::in_order{}};
    long long* const product = sycl::malloc_shared<long long>(1, queue);
    int* const largest = sycl::malloc_shared<int>(1, queue);
    int* const numbers = sycl::malloc_device<int>(K_COUNT, queue);
    *product = 1;
    queue.parallel_for(sycl::range<1>(K_COUNT),
                       [=](sycl::id<1> index)
                       {
                           numbers[index] = 7 - static_cast<int>(index[0] % 5);
                       });
    queue.parallel_for(sycl::range<1>(K_COUNT), sycl::reduction(product, sycl::plus<>()),
                       sycl::reduction(largest, sycl::maximum<>(),
                                       sycl::property::reduction::initialize_to_identity{}),
                       [=](sycl::id<1> index, auto& sum, auto& most)
                       {
                           sum += numbers[index] * 2LL;
                           most.combine(numbers[index]);
                       });
    queue.wait_and_throw();
    EXPECT_EQ(*product, 1 + 2LL * 600 * (7 + 6 + 5 + 4 + 3));
    EXPECT_EQ(*largest, 7);
    sycl::free(product, queue);
    sycl::free(largest, queue);
    sycl::free(numbers, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(MultipliesTwoMatricesInBuffers))
{
    constexpr std::size_t K_SIZE = 32;
    std::vector<float> products(K_SIZE * K_SIZE);
    {
        const sycl::range<2> extent(K_SIZE, K_SIZE);
        sycl::queue queue;
        sycl::buffer<float, 2> left(extent);
        sycl::buffer<float, 2> right(extent);
        sycl::buffer<float, 2> product(products.data(), extent);
        queue.submit(
            [&](sycl::handler& group)
            {
                const sycl::accessor to_left(left, group, sycl::write_only, sycl::no_init);
                const sycl::accessor to_right(right, group, sycl::write_only, sycl::no_init);
                group.parallel_for(extent,
                                   [=](sycl::item<2> item)
                                   {
                                       to_left[item] = static_cast<float>(item[0]);
                                       to_right[item] = static_cast<float>(item[1]);
                                   });
            });
        queue.submit(
            [&](sycl::handler& group)
            {
                const sycl::accessor row(left, group, sycl::read_only);
                const sycl::accessor column(right, group, sycl::read_only);
                const sycl::accessor sum(product, group, sycl::write_only);
                group.parallel_for(extent,
                                   [=](sycl::id<2> place)
                                   {
                                       sum[place] = 0.0F;
                                       for (std::size_t middle = 0; middle < K_SIZE; ++middle)
                                       {
                                           sum[place] +=
                                               row[place[0]][middle] * column[middle][place[1]];
                                       }
                                   });
            });
    }
    EXPECT_EQ(products[1 * K_SIZE + 1], 32.0F);
    EXPECT_EQ(products[3 * K_SIZE + 5], 3.0F * 5.0F * 32.0F);
}

TEST(Medium_Sycl, SY_IN_MODE(TurnsVectorsToLengthOne))
{
    constexpr std::size_t K_COUNT = 1000;
    sycl::queue queue;
    sycl::float3* const arrows = sycl::malloc_shared<sycl::float3>(K_COUNT, queue);
    float* const lengths = sycl::malloc_shared<float>(K_COUNT, queue);
    queue
        .parallel_for(K_COUNT,
                      [=](sycl::id<1> index)
                      {
                          float cosine = 0;
                          const float sine = sycl::sincos(static_cast<float>(index[0]), &cosine);
                          const sycl::float2 turned = sycl::float2(cosine, sine) * 5.0F;
                          arrows[index] = sycl::normalize(sycl::float3(turned, 12.0F));
                          lengths[index] = sycl::length(arrows[index].swizzle<0, 1>());
                      })
        .wait_and_throw();
    EXPECT_NEAR(arrows[0].x(), 5.0F / 13, 1e-6F);
    EXPECT_NEAR(arrows[K_COUNT - 1].z(), 12.0F / 13, 1e-6F);
    EXPECT_NEAR(lengths[K_COUNT - 1], 5.0F / 13, 1e-6F);
    sycl::free(arrows, queue);
    sycl::free(lengths, queue);
}

TEST(Medium_Sycl, SY_IN_MODE(AddsNumbersOf16Bits))
{
    constexpr std::size_t K_COUNT = 1000;
    sycl::half smallest(0);
    sycl::half total(0);
    {
        sycl::queue queue;
        sycl::buffer<sycl::half, 1> numbers{sycl::range<1>(K_COUNT)};
        queue.submit(
            [&](sycl::handler& group)
            {
                const sycl::accessor written(numbers, group, sycl::write_only, sycl::no_init);
                group.parallel_for(sycl::range<1>(K_COUNT),
                                   [=](sycl::id<1> index)
                                   {
                                       written[index] =
                                           sycl::sqrt(sycl::half(index[0] % 2 == 0 ? 16 : 4));
                                   });
            });
        sycl::buffer<sycl::half, 1> least(&smallest, sycl::range<1>(1));
        sycl::buffer<sycl::half, 1> sum(&total, sycl::range<1>(1));
        queue.submit(
            [&](sycl::handler& group)
            {
                const sycl::accessor read(numbers, group, sycl::read_only);
                group.parallel_for(
                    sycl::range<1>(K_COUNT),
                    sycl::reduction(least, group, sycl::minimum<sycl::half>(),
                                    sycl::property::reduction::initialize_to_identity{}),
                    sycl::reduction(sum, group, sycl::plus<sycl::half>()),
                    [=](sycl::id<1> index, auto& lowest, auto& added)
                    {
                        lowest.combine(read[index]);
                        added += read[index];
                    });
            });
        queue.wait_and_throw();
    }
    EXPECT_EQ(smallest, sycl::half(2));
    EXPECT_EQ(total, sycl::half(3000));
}

TEST(Medium_Sycl, SY_IN_MODE(CarriesATupleIntoAKernel))
{
    constexpr std::size_t K_COUNT = 100;
    sycl::queue queue;
    std::vector<std::pair<int, float>> pairs(K_COUNT, std::pair<int, float>(1, 0.5F));
    {
        sycl::buffer<std::pair<int, float>, 1> shared(pairs.data(), sycl::range<1>(K_COUNT));
        const std::tuple<int, float> changes(10, 2.0F);
        queue.submit(
            [&](sycl::handler& group)
            {
                const sycl::accessor changed(shared, group, sycl::read_write);
                group.parallel_for(sycl::range<1>(K_COUNT),
                                   [=](sycl::id<1> index)
                                   {
                                       changed[index].first += std::get<0>(changes);
                                       changed[index].second *= std::get<1>(changes);
                                   });
            });
        queue.wait_and_throw();
    }
    EXPECT_EQ(pairs[K_COUNT - 1].first, 11);
    EXPECT_EQ(pairs[K_COUNT - 1].second, 1.0F);
}
