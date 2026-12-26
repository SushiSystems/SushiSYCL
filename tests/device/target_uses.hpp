/**************************************************************************/
/* target_uses.hpp                                                        */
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
 * @file target_uses.hpp
 * @brief Declares functions that use everything a target of a device pass offers.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/memory_space.hpp>

/// @brief Adds two values.
struct UsedSum
{
        template <typename Value>
        Value operator()(const Value& left, const Value& right) const
        {
            return left + right;
        }
};

/// @brief Changes @p object with each atomic operation a @p Value has, in the memory @p space.
template <typename Target, typename Value>
void use_atomics(Value* object, Value value, SushiSYCL::MemorySpace space)
{
    using SushiSYCL::MemoryOrder;
    const SushiSYCL::AtomicAccess how{MemoryOrder::AcquireRelease, SushiSYCL::MemoryScope::Device,
                                      space};
    Value expected = Target::atomic_load(object, {MemoryOrder::Acquire, how.scope, space});
    Target::atomic_store(object, value, {MemoryOrder::Release, how.scope, space});
    static_cast<void>(
        Target::atomic_compare_exchange(object, expected, value, how, MemoryOrder::Relaxed));
    static_cast<void>(Target::atomic_exchange(object, value, how));
    static_cast<void>(Target::atomic_add(object, value, how));
    static_cast<void>(Target::atomic_min(object, value, how));
    static_cast<void>(Target::atomic_max(object, value, how));
    if constexpr (std::is_integral_v<Value>)
    {
        static_cast<void>(Target::atomic_and(object, value, how));
        static_cast<void>(Target::atomic_or(object, value, how));
        static_cast<void>(Target::atomic_xor(object, value, how));
    }
}

/// @brief Waits, exchanges and combines over @p scope, and writes to both kinds of local memory.
template <typename Target>
int use_group(SushiSYCL::GroupScope scope, int value)
{
    Target::fence(SushiSYCL::MemoryOrder::Sequential, SushiSYCL::MemoryScope::System);
    Target::barrier(scope, SushiSYCL::MemoryScope::Device);
    auto* const fixed = static_cast<int*>(Target::template static_local<64, alignof(int)>());
    auto* const sized = static_cast<int*>(Target::dynamic_local_base());
    fixed[Target::sub_group_id() % 16] = value;
    sized[0] = value;
    const int found = Target::any(scope, value == 0) ? 1 : 0;
    return found + Target::select(scope, value, 0) + Target::reduce(scope, value, UsedSum{}) +
           Target::inclusive_scan(scope, value, UsedSum{}) +
           Target::exclusive_scan(scope, value, 1, UsedSum{}) + fixed[0] + sized[0];
}

/// @brief Returns a sum over every math function of `float` or `double`.
template <typename Target, typename Number>
Number use_math(Number x, Number y, int whole)
{
    Number cosine;
    Number sum = Target::sincos(x, cosine) + Target::atan2(x, y) + Target::pow(x, y);
    sum += cosine + Target::pown(x, whole) + Target::ldexp(x, whole) + Target::hypot(x, y);
    sum += Target::acos(x) + Target::acosh(x) + Target::asin(x) + Target::asinh(x);
    sum += Target::atan(x) + Target::atanh(x) + Target::cos(x) + Target::cosh(x);
    sum += Target::cospi(x) + Target::sin(x) + Target::sinh(x) + Target::sinpi(x);
    sum += Target::tan(x) + Target::tanh(x) + Target::exp(x) + Target::exp2(x);
    sum += Target::exp10(x) + Target::expm1(x) + Target::log(x) + Target::log2(x);
    sum += Target::log10(x) + Target::log1p(x) + Target::sqrt(x) + Target::rsqrt(x);
    sum += Target::cbrt(x) + Target::erf(x) + Target::erfc(x) + Target::lgamma(x);
    sum += Target::tgamma(x) + Target::ceil(x) + Target::floor(x) + Target::rint(x);
    sum += Target::round(x) + Target::trunc(x) + Target::fabs(x) + Target::copysign(x, y);
    sum += Target::fmax(x, y) + Target::fmin(x, y) + Target::fmod(x, y) + Target::remainder(x, y);
    return sum + Target::fma(x, y, sum) + Target::widen_half(Target::narrow_to_half(x));
}
