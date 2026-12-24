/**************************************************************************/
/* test_register_kernel.cpp                                               */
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
 * @file test_register_kernel.cpp
 * @brief Checks under which names a launched kernel is known.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/register_kernel.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/commands/user_kernel.hpp>
#include <SushiSYCL/kernel_bundles/kernel_access.hpp>

#include "language_mode.hpp"
#include "listed_kernels.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::KernelBundlesTests;

namespace SushiSYCL::KernelBundlesTests
{
    /// @brief Wraps another kernel, as a reduction does.
    template <typename Kernel>
    struct WrappingKernel
    {
            void operator()(Index64<1> index) const
            {
                inner(index);
            }

            Kernel inner; /**< Is the kernel the program gave. */
    };

    /// @brief Is the kernel inside a wrapper.
    struct WrappedKernel
    {
            void operator()(Index64<1>) const
            {
            }
    };
} // namespace SushiSYCL::KernelBundlesTests

template <typename Kernel>
struct SushiSYCL::UserKernel<SushiSYCL::KernelBundlesTests::WrappingKernel<Kernel>>
    : SushiSYCL::UserKernel<Kernel>
{
};

namespace
{
    /// @brief Returns how the search for a kernel named by @p Name ends.
    template <typename Name>
    Status search_for()
    {
        SushiSYCL::Api::KernelReference kernel = nullptr;
        return SushiSYCL::Api::find_kernel(__builtin_sycl_unique_stable_name(Name), nullptr,
                                           kernel);
    }
} // namespace

TEST(Small_RegisterKernel, SY_IN_MODE(ListsAKernelBeforeTheProgramStarts))
{
    EXPECT_EQ(search_for<TypedKernel>(), Status::Ok);
    EXPECT_EQ(search_for<GivenName>(), Status::Ok);
    EXPECT_EQ(search_for<UnlaunchedKernel>(), Status::Unsupported);
}

TEST(Small_RegisterKernel, SY_IN_MODE(ListsANamedKernelUnderItsNameAlone))
{
    EXPECT_EQ(search_for<RenamedKernel>(), Status::Unsupported);
}

TEST(Small_RegisterKernel, SY_IN_MODE(ListsAWrappedKernelUnderTheTypeTheProgramGave))
{
    SushiSYCL::Api::register_kernel<void, SushiSYCL::Range64<1>, WrappingKernel<WrappedKernel>>();
    EXPECT_EQ(search_for<WrappedKernel>(), Status::Ok);
    EXPECT_EQ(search_for<WrappingKernel<WrappedKernel>>(), Status::Unsupported);
}
