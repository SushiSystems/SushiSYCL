/**************************************************************************/
/* test_answers.cpp                                                       */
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
 * @file test_answers.cpp
 * @brief Tests that a live answer is asked for again and stands before a fact.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_device.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>

#include <SushiSYCL/device_info/core_queries.hpp>

using namespace SushiSYCL::Runtime;

TEST(Small_GpuDevice, AsksAgainForALiveAnswerAlone)
{
    DeviceFacts facts;
    facts.set(K_CACHE_SIZE, std::uint64_t{64}).set(K_GLOBAL_MEMORY_SIZE, std::uint64_t{1});
    std::uint64_t memory = 10;
    const SushiSYCL::GpuBackend::GpuDevice device(
        facts,
        []() -> SushiSYCL::Result<std::unique_ptr<SushiSYCL::GpuBackend::GpuDriver>>
        {
            return SushiSYCL::Status::Unsupported;
        },
        {{K_GLOBAL_MEMORY_SIZE.name(), [&memory]
          {
              return ++memory;
          }}});
    EXPECT_EQ(ask(device, K_GLOBAL_MEMORY_SIZE).value(), 11U);
    EXPECT_EQ(ask(device, K_GLOBAL_MEMORY_SIZE).value(), 12U);
    EXPECT_EQ(ask(device, K_CACHE_SIZE).value(), 64U);
}
