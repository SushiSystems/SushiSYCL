/**************************************************************************/
/* machine_consumer.cpp                                                   */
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
 * @file machine_consumer.cpp
 * @brief Runs a kernel on the default device, for which the program was compiled by a word.
 * @author Mustafa Garip
 * @see tests/package/README.md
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
        sycl::queue queue;
        int* const numbers = sycl::malloc_device<int>(K_COUNT, queue);
        queue
            .parallel_for(sycl::range<1>(K_COUNT),
                          [=](sycl::id<1> index)
                          {
                              numbers[index] = static_cast<int>(index[0]);
                          })
            .wait_and_throw();
        int copies[K_COUNT] = {};
        queue.copy(numbers, copies, K_COUNT).wait_and_throw();
        sycl::free(numbers, queue);
        int sum = 0;
        for (const int number : copies)
        {
            sum += number;
        }
        std::printf("machine_consumer: sum %d on %s\n", sum,
                    queue.get_device().get_info<sycl::info::device::name>().c_str());
        return sum == K_COUNT * (K_COUNT - 1) / 2 ? 0 : 1;
    }
    catch (const sycl::exception& error)
    {
        std::printf("machine_consumer: %s\n", error.what());
        return 1;
    }
}
