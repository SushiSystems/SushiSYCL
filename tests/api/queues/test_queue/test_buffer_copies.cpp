/**************************************************************************/
/* test_buffer_copies.cpp                                                 */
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
 * @file test_buffer_copies.cpp
 * @brief Tests copies and fills of buffers against loops over their elements.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <numeric>
#include <random>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>

#include "language_mode.hpp"

using sycl::accessor;
using sycl::buffer;
using sycl::host_accessor;
using sycl::id;
using sycl::range;

namespace
{
    /// @brief Returns @p count numbers from @p first on.
    std::vector<int> numbers_from(int first, std::size_t count)
    {
        std::vector<int> numbers(count);
        std::iota(numbers.begin(), numbers.end(), first);
        return numbers;
    }

    /// @brief Is a block of elements inside a larger one.
    struct Block
    {
            range<3> extent; /**< Counts the elements around it. */
            range<3> shape;  /**< Counts its elements. */
            id<3> offset;    /**< Is its first element. */

            /// @brief Returns where its element at @p position is among those around it.
            std::size_t place_of(std::size_t position) const
            {
                const std::size_t column = position % shape[2] + offset[2];
                const std::size_t row = position / shape[2] % shape[1] + offset[1];
                const std::size_t slice = position / shape[2] / shape[1] + offset[0];
                return (slice * extent[1] + row) * extent[2] + column;
            }
    };

    /// @brief Makes random blocks.
    class Blocks final
    {
        public:
            /// @brief Returns a block that is whole in some dimensions.
            Block next()
            {
                Block block{{1, 1, 1}, {1, 1, 1}, {}};
                for (int dimension = 0; dimension < 3; ++dimension)
                {
                    const std::size_t extent = pick(1, 4);
                    const std::size_t shape = pick(0, 1) == 0 ? extent : pick(1, extent);
                    block.extent[dimension] = extent;
                    block.shape[dimension] = shape;
                    block.offset[dimension] = pick(0, extent - shape);
                }
                return block;
            }

        private:
            /// @brief Returns a random number from @p least to @p most.
            std::size_t pick(std::size_t least, std::size_t most)
            {
                return std::uniform_int_distribution<std::size_t>(least, most)(random_);
            }

            std::mt19937 random_{7};
    };

    /// @brief Copies @p from to @p to on @p queue and returns whether each element is right.
    bool copies_right(sycl::queue& queue, const Block& from, const Block& to)
    {
        std::vector<int> source = numbers_from(1, from.extent.size());
        std::vector<int> destination(to.extent.size(), -1);
        std::vector<int> expected = destination;
        for (std::size_t position = 0; position < from.shape.size(); ++position)
        {
            expected[to.place_of(position)] = source[from.place_of(position)];
        }
        {
            buffer<int, 3> source_buffer(source.data(), from.extent);
            buffer<int, 3> destination_buffer(destination.data(), to.extent);
            queue.copy(accessor(source_buffer, from.shape, from.offset, sycl::read_only),
                       accessor(destination_buffer, to.shape, to.offset, sycl::write_only));
        }
        return destination == expected;
    }
} // namespace

TEST(Medium_QueueBufferCopies, SY_IN_MODE(MoveAnyBlockToAnyOther))
{
    sycl::queue queue;
    Blocks blocks;
    int copies = 0;
    int mistakes = 0;
    while (copies < 300)
    {
        const Block from = blocks.next();
        const Block to = blocks.next();
        if (from.shape.size() <= to.shape.size())
        {
            ++copies;
            mistakes += copies_right(queue, from, to) ? 0 : 1;
        }
    }
    EXPECT_EQ(mistakes, 0);
}

TEST(Medium_QueueBufferCopies, SY_IN_MODE(RefuseADestinationThatIsTooSmall))
{
    sycl::queue queue;
    buffer<int> large(4);
    buffer<int> small(3);
    try
    {
        queue.copy(accessor(large, sycl::read_only), accessor(small, sycl::write_only));
        FAIL() << "a copy fits into a smaller accessor";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}

TEST(Medium_QueueBufferCopies, SY_IN_MODE(GoFromAndToTheMemoryOfTheProgram))
{
    sycl::queue queue;
    const std::vector<int> source = numbers_from(1, 6);
    std::array<int, 6> back{};
    std::vector<int> around(20, -1);
    {
        buffer<int, 2> table(around.data(), range<2>(4, 5));
        const accessor block(table, range<2>(2, 3), id<2>(1, 1), sycl::read_write);
        queue.copy(source.data(), block);
        queue.copy(block, back.data()).wait();
    }
    EXPECT_TRUE(std::equal(source.begin(), source.end(), back.begin()));
    EXPECT_EQ(around[6], 1);
    EXPECT_EQ(around[13], 6);
    EXPECT_EQ(std::count(around.begin(), around.end(), -1), 14);
}

TEST(Medium_QueueBufferCopies, SY_IN_MODE(ShareTheirMemoryUntilTheyHaveEnded))
{
    sycl::queue queue;
    buffer<int> numbers(1);
    std::weak_ptr<int> from;
    const auto to = std::make_shared<int>(0);
    {
        // The copy waits for the host, which lets go of the source before that.
        const host_accessor held(numbers, sycl::read_only);
        auto source = std::make_shared<int>(5);
        from = source;
        queue.copy(source, accessor(numbers, sycl::write_only));
        queue.copy(accessor(numbers, sycl::read_only), to);
        source.reset();
        EXPECT_FALSE(from.expired());
    }
    queue.wait();
    EXPECT_EQ(*to, 5);
    EXPECT_TRUE(from.expired());
    EXPECT_EQ(to.use_count(), 1);
}

TEST(Medium_QueueBufferCopies, SY_IN_MODE(FillABlockAndNothingElse))
{
    sycl::queue queue;
    std::vector<double> table(20, 1.0);
    std::vector<short> row(8, 1);
    {
        buffer<double, 2> table_buffer(table.data(), range<2>(4, 5));
        buffer<short> row_buffer(row);
        queue.fill(accessor(table_buffer, range<2>(2, 2), id<2>(1, 3), sycl::write_only), 2.5);
        queue.submit(
            [&](sycl::handler& group)
            {
                group.fill(accessor(row_buffer, group, range<1>(3), id<1>(4)), short{9});
            });
    }
    EXPECT_EQ(std::count(table.begin(), table.end(), 2.5), 4);
    EXPECT_EQ(table[8] + table[9] + table[13] + table[14], 10.0);
    EXPECT_EQ(row, (std::vector<short>{1, 1, 1, 1, 9, 9, 9, 1}));
}

TEST(Medium_QueueBufferCopies, SY_IN_MODE(BringTheHostUpToDate))
{
    sycl::queue queue;
    std::vector<int> numbers(100);
    buffer shown(numbers.data(), range<1>(numbers.size()));
    queue.fill(accessor(shown, sycl::write_only), 4);
    queue.update_host(accessor(shown, sycl::read_only)).wait();
    EXPECT_EQ(numbers[99], 4);
}

TEST(Medium_QueueBufferCopies, SY_IN_MODE(RefuseAPlaceholderNobodyRequired))
{
    sycl::queue queue;
    buffer<int> numbers(4);
    const accessor forgotten(numbers, sycl::read_only);
    int out[4] = {};
    try
    {
        queue.submit(
            [&](sycl::handler& group)
            {
                group.copy(forgotten, out);
            });
        FAIL() << "a copy found memory for a placeholder";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::kernel_argument);
    }
}
