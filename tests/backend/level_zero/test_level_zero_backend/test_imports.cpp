/**************************************************************************/
/* test_imports.cpp                                                       */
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
 * @file test_imports.cpp
 * @brief Tests memory and semaphores of Vulkan on a GPU of Level Zero.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include "fake_level_zero.hpp"

using namespace SushiSYCL::Runtime;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::LevelZeroBackend::StructureType;

namespace
{
    /// @brief Opens the fake GPU for each test.
    class Small_LevelZeroImports : public testing::Test
    {
        protected:
            std::unique_ptr<Context> context_ = open_fake_level_zero();
            ExternalMemoryCapability* memory_ = context_->capability<ExternalMemoryCapability>();
            ExternalSemaphoreCapability* semaphores_ =
                context_->capability<ExternalSemaphoreCapability>();
    };

    /// @brief Returns the answer of the fake GPU to @p query.
    template <typename Value>
    Value answer(DeviceQuery<Value> query)
    {
        return ask(*fake_level_zero_backend().find_platforms().at(0).devices.at(0), query).value();
    }
} // namespace

TEST_F(Small_LevelZeroImports, AllocateMemoryOnceAndMapPartsOfIt)
{
    level_zero_record().calls.clear();
    const auto memory = memory_->import_memory({platform_memory_kind(), {}, 1024});
    ASSERT_TRUE(memory);
    EXPECT_NE(level_zero_record().imported, nullptr);
    auto* const start = static_cast<std::byte*>(memory_->map(memory.value(), {0, 16}).value());
    EXPECT_EQ(memory_->unmap(start), Status::Ok);
    EXPECT_EQ(memory_->map(memory.value(), {64, 960}).value(), start + 64);
    EXPECT_EQ(memory_->unmap(start + 64), Status::Ok);
    EXPECT_EQ(memory_->release(memory.value()), Status::Ok);
    EXPECT_EQ(level_zero_record().calls,
              (std::vector<std::string>{"mem_alloc_device", "mem_free"}));
}

TEST_F(Small_LevelZeroImports, MapNothingOutsideTheMemory)
{
    const auto memory = memory_->import_memory({platform_memory_kind(), {}, 1024});
    ASSERT_TRUE(memory);
    const SushiLog::LogCapture capture;
    EXPECT_FALSE(memory_->map(memory.value(), {64, 961}));
    EXPECT_FALSE(memory_->map(memory.value(), {1025, 1}));
    EXPECT_EQ(memory_->release(memory.value()), Status::Ok);
}

TEST_F(Small_LevelZeroImports, GiveAWaitAndASignalTheirOwnStructures)
{
    const std::unique_ptr<Stream> stream = context_->create_stream().value();
    const auto semaphore = semaphores_->import_semaphore({platform_timeline_kind(), {}});
    ASSERT_TRUE(semaphore);
    EXPECT_NE(level_zero_record().semaphore.next, nullptr);
    EXPECT_GT(level_zero_record().semaphore.kind, 2U);
    EXPECT_EQ(semaphores_->wait(*stream, semaphore.value(), 5), Status::Ok);
    EXPECT_EQ(level_zero_record().semaphore_value.type, StructureType::SemaphoreWait);
    EXPECT_EQ(level_zero_record().semaphore_value.value, 5U);
    EXPECT_EQ(semaphores_->signal(*stream, semaphore.value(), 6), Status::Ok);
    EXPECT_EQ(level_zero_record().semaphore_value.type, StructureType::SemaphoreSignal);
    EXPECT_EQ(level_zero_record().semaphore_value.value, 6U);
    EXPECT_EQ(semaphores_->release(semaphore.value()), Status::Ok);
}

TEST(Small_LevelZeroWithoutImports, OffersNoSemaphoresWithoutTheExtension)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().has_semaphores = false;
    level_zero_record().memory_imports = 0;
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_FALSE(ask(device, K_ASPECT_EXTERNAL_MEMORY).value());
    EXPECT_FALSE(ask(device, K_ASPECT_EXTERNAL_SEMAPHORE).value());
    const std::unique_ptr<Context> context = platforms[0].devices[0]->open_context().value();
    EXPECT_EQ(context->capability<ExternalMemoryCapability>(), nullptr);
    EXPECT_EQ(context->capability<ExternalSemaphoreCapability>(), nullptr);
}

TEST(Small_LevelZeroWithoutImports, ListsBothKindsOfSemaphoresWithIt)
{
    EXPECT_TRUE(answer(K_ASPECT_EXTERNAL_MEMORY));
    EXPECT_EQ(answer(K_EXTERNAL_SEMAPHORE_KINDS).size(), 2U);
}
