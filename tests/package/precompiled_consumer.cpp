/**************************************************************************/
/* precompiled_consumer.cpp                                               */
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
 * @file precompiled_consumer.cpp
 * @brief Launches a kernel from a source whose SYCL header is precompiled.
 * @author Mustafa Garip
 */
#ifndef CONSUMER_HAS_READ_SYCL
#include <sycl/sycl.hpp>
#endif

#include <cstdio>

/**
 * @brief Doubles 256 numbers in a kernel and compares the last one.
 * @return 0 when it is right, 1 otherwise.
 */
int main()
{
    constexpr std::size_t K_COUNT = 256;
    try
    {
        sycl::queue queue{sycl::cpu_selector_v};
        int* const numbers = sycl::malloc_shared<int>(K_COUNT, queue);
        queue
            .parallel_for(sycl::range<1>(K_COUNT),
                          [=](sycl::id<1> index)
                          {
                              numbers[index] = 2 * static_cast<int>(index[0]);
                          })
            .wait_and_throw();
        const int last = numbers[K_COUNT - 1];
        sycl::free(numbers, queue);
        std::printf("precompiled_consumer: last %d\n", last);
        return last == 510 ? 0 : 1;
    }
    catch (const sycl::exception& error)
    {
        std::printf("precompiled_consumer: %s\n", error.what());
        return 1;
    }
}
