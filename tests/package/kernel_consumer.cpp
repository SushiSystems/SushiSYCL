/**************************************************************************/
/* kernel_consumer.cpp                                                    */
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
 * @file kernel_consumer.cpp
 * @brief Runs a kernel that the installed `sushisycl++` compiled.
 * @author Mustafa Garip
 * @see tests/package/kernel_consumer.cpp/README.md
 */

#include <sycl/sycl.hpp>

#include <cstdio>

/**
 * @brief Writes the number of each work-item and compares the sum with the formula.
 * @return 0 when they match, 1 otherwise.
 */
int main()
{
    constexpr int K_COUNT = 1000;
    try
    {
        sycl::queue queue{sycl::cpu_selector_v};
        int* const numbers = sycl::malloc_shared<int>(K_COUNT, queue);
        queue
            .parallel_for(sycl::range<1>(K_COUNT),
                          [=](sycl::id<1> index)
                          {
                              numbers[index] = static_cast<int>(index[0]);
                          })
            .wait_and_throw();
        int sum = 0;
        for (int index = 0; index < K_COUNT; ++index)
        {
            sum += numbers[index];
        }
        sycl::free(numbers, queue);
        std::printf("kernel_consumer: sum %d\n", sum);
        return sum == K_COUNT * (K_COUNT - 1) / 2 ? 0 : 1;
    }
    catch (const sycl::exception& error)
    {
        std::printf("kernel_consumer: %s\n", error.what());
        return 1;
    }
}
