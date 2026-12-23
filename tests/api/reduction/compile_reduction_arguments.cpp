/**************************************************************************/
/* compile_reduction_arguments.cpp                                        */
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
 * @file compile_reduction_arguments.cpp
 * @brief Checks which arguments of a `parallel_for` are reductions.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/reduction_arguments.hpp>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/identity_source.hpp>

using SushiSYCL::Api::takes_reductions_v;

namespace ReductionArgumentsChecks
{
    /// @brief Stands for a kernel.
    struct Kernel
    {
    };

    using Term = SushiSYCL::Api::ReductionTerm<int, sycl::plus<>, SushiSYCL::Api::NoIdentity<int>>;
} // namespace ReductionArgumentsChecks

using ReductionArgumentsChecks::Kernel;
using ReductionArgumentsChecks::Term;

static_assert(takes_reductions_v<Term, Kernel>);
static_assert(takes_reductions_v<Term, Term, Term, Kernel>);
static_assert(!takes_reductions_v<>);
static_assert(!takes_reductions_v<Kernel>);
static_assert(!takes_reductions_v<Term>);
static_assert(!takes_reductions_v<Term, Term>);
static_assert(!takes_reductions_v<Kernel, Kernel>);
static_assert(!takes_reductions_v<Term, Kernel, Kernel>);
