/**************************************************************************/
/* atomic_ref.hpp                                                         */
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
 * @file atomic_ref.hpp
 * @brief Declares the reference whose operations no other work-item can split.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/atomics/atomic_integer.hpp>
#include <SushiSYCL/atomics/atomic_number.hpp>
#include <SushiSYCL/atomics/atomic_pointer.hpp>
#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says whether objects of @p Value have atomic operations on every device.
    template <typename Value>
    inline constexpr bool is_atomic_value_v =
        std::is_pointer_v<Value> ||
        ((std::is_integral_v<Value> || std::is_floating_point_v<Value>) &&
         (sizeof(Value) == 4 || sizeof(Value) == 8));

    /// @brief Is the class with the operations of a @p Value.
    template <typename Value, sycl::memory_order Order, sycl::memory_scope Scope,
              sycl::access::address_space Space>
    using AtomicOperations = std::conditional_t<
        std::is_pointer_v<Value>, AtomicPointer<Value, Order, Scope, Space>,
        std::conditional_t<std::is_integral_v<Value>, AtomicInteger<Value, Order, Scope, Space>,
                           AtomicNumber<Value, Order, Scope, Space>>>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Refers to an object whose value work-items change in single steps.
         *
         * While one lives, every access to the object goes through an `atomic_ref`.
         *
         * @tparam T An integer or a floating-point number of 4 or 8 bytes, or a pointer.
         * @tparam DefaultOrder `relaxed`, `acq_rel` or `seq_cst`.
         */
        template <typename T, memory_order DefaultOrder, memory_scope DefaultScope,
                  access::address_space Space = access::address_space::generic_space>
        class atomic_ref final
            : public SushiSYCL::Api::AtomicOperations<T, DefaultOrder, DefaultScope, Space>
        {
                static_assert(SushiSYCL::Api::is_atomic_value_v<T>,
                              "An atomic_ref takes a number of 4 or 8 bytes or a pointer.");
                static_assert(Space != access::address_space::private_space,
                              "No other work-item reaches private memory.");

                using Operations =
                    SushiSYCL::Api::AtomicOperations<T, DefaultOrder, DefaultScope, Space>;

            public:
                /// @brief Refers to @p object.
                explicit atomic_ref(T& object) noexcept : Operations(object)
                {
                }

                atomic_ref(const atomic_ref&) noexcept = default;
                atomic_ref& operator=(const atomic_ref&) = delete;

                /// @brief Gives the object the value @p desired and returns that.
                T operator=(T desired) const noexcept
                {
                    this->store(desired);
                    return desired;
                }
        };
    } // namespace sushisycl_v0
} // namespace sycl
