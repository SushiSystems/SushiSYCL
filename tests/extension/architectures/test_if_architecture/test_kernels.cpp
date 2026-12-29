/**************************************************************************/
/* test_kernels.cpp                                                       */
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
 * @file test_kernels.cpp
 * @brief Checks that a kernel is compiled for the architecture its device names.
 * @author Mustafa Garip
 * @see tests/extension/architectures/README.md
 */

#include <SushiSYCL/architectures/if_architecture.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/architectures/architecture_descriptor.hpp>
#include <SushiSYCL/queues/queue.hpp>

#include "language_mode.hpp"
#include "shared_vector.hpp"

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::architecture;

namespace
{
    /// @brief Returns 1 in a pass for @p Candidate, else 0.
    template <architecture Candidate>
    int is_compiled_for()
    {
        int answer = 0;
        experimental::if_architecture_is<Candidate>(
            [&answer]
            {
                answer = 1;
            });
        return answer;
    }

    /// @brief Writes one answer for each of @p Candidates.
    template <architecture... Candidates>
    struct NamesItsArchitecture
    {
            int* answers; /**< Holds one element for each candidate. */

            void operator()() const
            {
                int index = 0;
                ((answers[index++] = is_compiled_for<Candidates>()), ...);
            }
    };

    /// @brief Expects a kernel to answer for each of @p Candidates what its device answers.
    template <architecture... Candidates>
    void expect_the_architecture_of_the_device()
    {
        sycl::queue queue;
        SharedVector<int> answers = shared_vector(queue, sizeof...(Candidates), -1);
        queue.single_task(NamesItsArchitecture<Candidates...>{answers.data()}).wait_and_throw();
        const sycl::device device = queue.get_device();
        EXPECT_EQ(on_host(answers),
                  (std::vector<int>{(device.ext_oneapi_architecture_is(Candidates) ? 1 : 0)...}));
    }
} // namespace

TEST(Medium_IfArchitectureInKernels, SY_IN_MODE(NamesTheArchitectureOfTheDevice))
{
    expect_the_architecture_of_the_device<
        architecture::x86_64, architecture::nvidia_gpu_sm_75, architecture::nvidia_gpu_sm_86,
        architecture::nvidia_gpu_sm_89, architecture::amd_gpu_gfx1036>();
}
