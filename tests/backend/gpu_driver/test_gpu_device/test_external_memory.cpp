/**************************************************************************/
/* test_external_memory.cpp                                               */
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
 * @file test_external_memory.cpp
 * @brief Tests memory of another interface in a GPU's context.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/external_resources/external_memory.hpp>

#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Opens a context whose driver imports memory for each test.
    class Small_GpuExternalMemory : public testing::Test
    {
        protected:
            /// @brief Returns the address of 100 bytes behind the first 128 of imported memory.
            SushiSYCL::Result<void*> map()
            {
                return imports_->map(memory_, {128, 100});
            }

            DriverRecord record_;
            std::unique_ptr<Context> context_ = open_recorded(record_);
            ExternalMemoryCapability* imports_ = context_->capability<ExternalMemoryCapability>();
            ImportedMemory memory_ =
                imports_->import_memory({ExternalMemoryKind::NtHandle, {}, 1024}).value();
    };
} // namespace

TEST_F(Small_GpuExternalMemory, IsUsmOfTheDeviceWhileItIsMapped)
{
    void* const address = map().value();
    const auto found = context_->memory().describe(static_cast<std::byte*>(address) + 99);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->kind, MemoryKind::Device);
    EXPECT_EQ(found->size, 100U);
    EXPECT_EQ(imports_->unmap(address), Status::Ok);
    EXPECT_FALSE(context_->memory().describe(address));
    EXPECT_EQ(imports_->release(memory_), Status::Ok);
    EXPECT_EQ(record_.calls,
              (Calls{"import_memory 1024", "map 128+100", "unmap 128", "release_memory 1"}));
}

TEST_F(Small_GpuExternalMemory, IsNotFreedAsUsm)
{
    void* const address = map().value();
    const SushiLog::LogCapture capture;
    EXPECT_NE(context_->memory().release(address), Status::Ok);
    EXPECT_TRUE(context_->memory().describe(address));
}

TEST_F(Small_GpuExternalMemory, IsUnmappedOnce)
{
    void* const address = map().value();
    ASSERT_EQ(imports_->unmap(address), Status::Ok);
    const SushiLog::LogCapture capture;
    EXPECT_EQ(imports_->unmap(address), Status::BackendFailure);
    EXPECT_EQ(record_.calls.back(), "unmap 128");
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST_F(Small_GpuExternalMemory, IsUnknownWhenTheDriverDoesNotMapIt)
{
    record_.failures["map"] = Status::BackendFailure;
    EXPECT_EQ(map().status(), Status::BackendFailure);
    EXPECT_FALSE(context_->memory().describe(record_.memory.data() + 128));
}

TEST(Small_GpuWithoutImports, HasNoCapabilityForThem)
{
    DriverRecord record;
    record.shares_with_others = false;
    EXPECT_EQ(open_recorded(record)->capability<ExternalMemoryCapability>(), nullptr);
}
