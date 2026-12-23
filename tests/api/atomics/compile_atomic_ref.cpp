/**************************************************************************/
/* compile_atomic_ref.cpp                                                 */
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
 * @file compile_atomic_ref.cpp
 * @brief Checks the type of an atomic reference.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#include <SushiSYCL/atomics/atomic_ref.hpp>

#include <cstddef>
#include <type_traits>

namespace AtomicRefChecks
{
    using Counter =
        sycl::atomic_ref<unsigned int, sycl::memory_order::acq_rel, sycl::memory_scope::work_group>;
    using Pointer =
        sycl::atomic_ref<float*, sycl::memory_order::seq_cst, sycl::memory_scope::device>;
} // namespace AtomicRefChecks

using AtomicRefChecks::Counter;
using AtomicRefChecks::Pointer;

static_assert(std::is_trivially_copy_constructible_v<Counter>);
static_assert(!std::is_copy_assignable_v<Counter>);
static_assert(!std::is_convertible_v<unsigned int&, Counter>);
static_assert(std::is_same_v<Counter::value_type, unsigned int>);
static_assert(std::is_same_v<Counter::difference_type, unsigned int>);
static_assert(std::is_same_v<Pointer::difference_type, std::ptrdiff_t>);
static_assert(Counter::default_read_order == sycl::memory_order::acquire);
static_assert(Counter::default_write_order == sycl::memory_order::release);
static_assert(Counter::default_read_modify_write_order == sycl::memory_order::acq_rel);
static_assert(Counter::default_scope == sycl::memory_scope::work_group);
static_assert(Counter::required_alignment == 4 && Pointer::required_alignment == 8);
static_assert(Counter::is_always_lock_free);
