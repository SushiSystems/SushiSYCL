/**************************************************************************/
/* sycl_consumer.cpp                                                      */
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
 * @file sycl_consumer.cpp
 * @brief Allocates, fills and copies on a queue of the installed library, without a kernel.
 * @author Mustafa Garip
 * @see tests/package/README.md
 */

#include <sycl/sycl.hpp>

#include <cstdio>

static_assert(CONSUMER_LANGUAGE_MODE != 17 || __cplusplus < 202002L,
              "SushiSYCL::SushiSYCL raised the language mode of a C++17 consumer");

/**
 * @brief Moves numbers through device memory and compares them with what was written.
 * @return 0 when they match, 1 otherwise.
 */
int main()
{
    constexpr int K_COUNT = 1000;
    try
    {
        sycl::queue queue;
        int* const on_device = sycl::malloc_device<int>(K_COUNT, queue);
        int* const on_host = sycl::malloc_host<int>(K_COUNT, queue);
        const sycl::event filled = queue.fill(on_device, 7, K_COUNT);
        queue.copy(on_device, on_host, K_COUNT, filled).wait_and_throw();
        int sum = 0;
        for (int index = 0; index < K_COUNT; ++index)
        {
            sum += on_host[index];
        }
        sycl::free(on_device, queue);
        sycl::free(on_host, queue);
        std::printf("sycl_consumer: %s, sum %d\n",
                    queue.get_device().get_info<sycl::info::device::name>().c_str(), sum);
        return sum == 7 * K_COUNT ? 0 : 1;
    }
    catch (const sycl::exception& error)
    {
        std::fprintf(stderr, "sycl_consumer: %s\n", error.what());
        return 1;
    }
}
