/**************************************************************************/
/* test_group_partial.cpp                                                 */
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
 * @file test_group_partial.cpp
 * @brief Tests how a group brings together partial values of a few and of many bytes.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/group_partial.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/array_reduction_term.hpp>
#include <SushiSYCL/reduction/identity_source.hpp>
#include <SushiSYCL/reduction/term_pack.hpp>

#include "one_group.hpp"

using namespace SushiSYCL::Api;

namespace
{
    using Zero = KnownIdentity<std::uint64_t, sycl::plus<>>;

    /// @brief Reduces to @p Count variables.
    template <std::size_t Count>
    using Sums = ArrayReductionTerm<std::uint64_t, Count, sycl::plus<>, Zero>;

    /// @brief Reduces to @p Count variables, and to one more.
    template <std::size_t Count>
    using SumsAndOne = TermPack<Sums<Count>, ReductionTerm<std::uint64_t, sycl::plus<>, Zero>>;

    /// @brief Returns @p Count variables and one more after 12 work-items have added to them.
    ///
    /// The work-item `i` adds `i` times the place plus one to each, and 1 to the last.
    template <std::size_t Count>
    std::vector<std::uint64_t> sums_of_one_group()
    {
        constexpr std::size_t K_ITEMS = 12;
        std::vector<std::uint64_t> variables(Count + 1, 0);
        const SumsAndOne<Count> terms(Sums<Count>(variables.data(), {}, {}, false),
                                      {variables.data() + Count, {}, {}, false});
        const auto finished =
            results_in_group(K_ITEMS,
                             [&terms](std::uint64_t item)
                             {
                                 auto partial = terms.start();
                                 terms.with_reducers(partial,
                                                     [item](auto& sums, auto& one)
                                                     {
                                                         for (std::size_t i = 0; i < Count; ++i)
                                                         {
                                                             sums[i] += item * (i + 1);
                                                         }
                                                         one += 1;
                                                     });
                                 const auto total = group_partial(terms, partial);
                                 if (item == 0)
                                 {
                                     terms.finish(total);
                                 }
                                 return 0;
                             });
        static_cast<void>(finished);
        return variables;
    }

    /// @brief Returns what the variables hold then: 66 times the place plus one, and 12.
    std::vector<std::uint64_t> expected_sums(std::size_t count)
    {
        std::vector<std::uint64_t> sums;
        std::generate_n(std::back_inserter(sums), count,
                        [&sums]
                        {
                            return 66 * (sums.size() + 1);
                        });
        sums.push_back(12);
        return sums;
    }
} // namespace

static_assert(sizeof(SumsAndOne<3>::Partial) <= K_EXCHANGE_BYTES);
static_assert(sizeof(SumsAndOne<77>::Partial) > 2 * K_EXCHANGE_BYTES);

TEST(Small_GroupPartial, ExchangesAFewVariablesAtOnce)
{
    EXPECT_EQ(sums_of_one_group<3>(), expected_sums(3));
}

TEST(Small_GroupPartial, ExchangesManyVariablesInParts)
{
    EXPECT_EQ(sums_of_one_group<77>(), expected_sums(77));
}
