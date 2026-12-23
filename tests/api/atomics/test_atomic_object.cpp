/**************************************************************************/
/* test_atomic_object.cpp                                                 */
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
 * @file test_atomic_object.cpp
 * @brief Tests the operations every kind of atomic object has.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#include <SushiSYCL/atomics/atomic_object.hpp>

#include <gtest/gtest.h>

#include <type_traits>

#include "plain_atomic.hpp"

namespace
{
    /// @brief Runs a test for a number of each kind and for a pointer.
    template <typename Value>
    class Small_AtomicObject : public ::testing::Test
    {
        protected:
            /// @brief Returns the @p number th of a few different values.
            static Value value(int number)
            {
                if constexpr (std::is_pointer_v<Value>)
                {
                    return &places_[number];
                }
                else
                {
                    return static_cast<Value>(number);
                }
            }

        private:
            static inline int places_[8] = {};
    };

    using Values =
        ::testing::Types<int, unsigned int, long, unsigned long long, float, double, int*>;
} // namespace

TYPED_TEST_SUITE(Small_AtomicObject, Values);

TYPED_TEST(Small_AtomicObject, IsReadAndWritten)
{
    TypeParam object = this->value(1);
    const PlainAtomic<TypeParam> atomic(object);
    EXPECT_EQ(atomic.load(), this->value(1));
    atomic.store(this->value(2));
    EXPECT_EQ(static_cast<TypeParam>(atomic), this->value(2));
    EXPECT_EQ(atomic = this->value(3), this->value(3));
    EXPECT_EQ(atomic.exchange(this->value(4)), this->value(3));
    EXPECT_EQ(object, this->value(4));
}

TYPED_TEST(Small_AtomicObject, IsExchangedOnlyForTheExpectedValue)
{
    TypeParam object = this->value(1);
    const PlainAtomic<TypeParam> atomic(object);
    TypeParam expected = this->value(2);
    EXPECT_FALSE(atomic.compare_exchange_strong(expected, this->value(3)));
    EXPECT_EQ(expected, this->value(1));
    EXPECT_TRUE(atomic.compare_exchange_weak(expected, this->value(3), sycl::memory_order::acq_rel,
                                             sycl::memory_order::release));
    EXPECT_EQ(object, this->value(3));
}
