/**************************************************************************/
/* test_resource_access.cpp                                               */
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
 * @file test_resource_access.cpp
 * @brief Tests how the library hands a resource to the backend of a device.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/resource_access.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include <SushiSYCL/device_info/device_facts.hpp>
#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>

#include "extension/offering_device.hpp"
#include "runtime/runtime_root/fake_backend.hpp"

using SushiSYCL::Result;
using SushiSYCL::Status;
using namespace SushiSYCL::Api;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Imports one piece of memory and notes what it was asked for.
    class OneMemory final : public ExternalMemoryCapability
    {
        public:
            Result<ImportedMemory> import_memory(const ExternalMemoryRequest& request) override
            {
                requests.push_back(request);
                return ImportedMemory{11};
            }

            Result<void*> map(ImportedMemory memory, const MemoryPart& part) override
            {
                is_known = memory == ImportedMemory{11};
                return bytes + part.offset;
            }

            Status unmap(void* address) override
            {
                return address == bytes + 16 ? Status::Ok : Status::BackendFailure;
            }

            Status release(ImportedMemory memory) override
            {
                return memory == ImportedMemory{11} ? Status::Ok : Status::BackendFailure;
            }

            std::vector<ExternalMemoryRequest> requests; /**< Lists the imports. */
            char bytes[64] = {};                         /**< Is the memory. */
            bool is_known = false; /**< Says whether a mapping named the memory. */
    };

    /// @brief Imports one semaphore and notes what it was asked for.
    class OneSemaphore final : public ExternalSemaphoreCapability
    {
        public:
            Result<ImportedSemaphore>
            import_semaphore(const ExternalSemaphoreRequest& request) override
            {
                requests.push_back(request);
                return ImportedSemaphore{12};
            }

            Status release(ImportedSemaphore semaphore) override
            {
                return semaphore == ImportedSemaphore{12} ? Status::Ok : Status::BackendFailure;
            }

            Status wait(Stream&, ImportedSemaphore, std::uint64_t) override
            {
                return Status::Unsupported;
            }

            Status signal(Stream&, ImportedSemaphore, std::uint64_t) override
            {
                return Status::Unsupported;
            }

            std::vector<ExternalSemaphoreRequest> requests; /**< Lists the imports. */
    };

    /// @brief Returns a GPU of @p backend that takes the kinds 0 and 3 of memory and semaphores,
    /// and whose context offers @p capability unless it is null.
    template <typename Capability>
    std::unique_ptr<RuntimeDevice> gpu_with(const Backend& backend, Capability* capability)
    {
        DeviceFacts facts = facts_of(DeviceKind::Gpu, "gpu");
        facts.set(K_EXTERNAL_MEMORY_KINDS, std::vector<std::uint64_t>{0, 3})
            .set(K_EXTERNAL_SEMAPHORE_KINDS, std::vector<std::uint64_t>{0, 3});
        return std::make_unique<RuntimeDevice>(
            backend, 0, 0, DeviceKind::Gpu,
            std::make_unique<OfferingDevice<Capability>>(std::move(facts), capability));
    }
} // namespace

TEST(Small_ResourceAccess, TakesMemoryThroughItsLife)
{
    const FakeBackend backend("gpus");
    OneMemory memories;
    const auto device = gpu_with<ExternalMemoryCapability>(backend, &memories);
    std::uintptr_t memory = 0;
    ASSERT_EQ(import_memory(device.get(), {3, nullptr, nullptr, 9}, 64, memory), Status::Ok);
    ASSERT_EQ(memories.requests.size(), 1U);
    EXPECT_EQ(memories.requests[0].kind, ExternalMemoryKind::DmaBuffer);
    EXPECT_EQ(memories.requests[0].resource.file_descriptor, 9);
    EXPECT_EQ(memories.requests[0].size, 64U);
    void* address = nullptr;
    ASSERT_EQ(map_memory(device.get(), memory, 16, 8, address), Status::Ok);
    EXPECT_TRUE(memories.is_known);
    EXPECT_EQ(address, memories.bytes + 16);
    EXPECT_EQ(unmap_memory(device.get(), address), Status::Ok);
    EXPECT_EQ(release_memory(device.get(), memory), Status::Ok);
}

TEST(Small_ResourceAccess, TakesASemaphoreThroughItsLife)
{
    const FakeBackend backend("gpus");
    OneSemaphore semaphores;
    const auto device = gpu_with<ExternalSemaphoreCapability>(backend, &semaphores);
    std::uintptr_t semaphore = 0;
    ASSERT_EQ(import_semaphore(device.get(), {3, nullptr, nullptr, 9}, semaphore), Status::Ok);
    ASSERT_EQ(semaphores.requests.size(), 1U);
    EXPECT_EQ(semaphores.requests[0].kind, ExternalSemaphoreKind::TimelineFileDescriptor);
    EXPECT_EQ(semaphores.requests[0].resource.file_descriptor, 9);
    EXPECT_EQ(release_semaphore(device.get(), semaphore), Status::Ok);
}

TEST(Small_ResourceAccess, RefusesAKindTheDeviceDoesNotListWithoutAskingItsDriver)
{
    const FakeBackend backend("gpus");
    OneMemory memories;
    const auto device = gpu_with<ExternalMemoryCapability>(backend, &memories);
    std::uintptr_t memory = 1;
    EXPECT_EQ(import_memory(device.get(), {1, &memory, nullptr, -1}, 64, memory),
              Status::Unsupported);
    EXPECT_TRUE(memories.requests.empty());
}

TEST(Small_ResourceAccess, RefusesADeviceWithoutTheCapability)
{
    const FakeBackend backend("gpus");
    const auto device = gpu_with<ExternalMemoryCapability>(backend, nullptr);
    std::uintptr_t resource = 0;
    void* address = nullptr;
    EXPECT_EQ(import_memory(device.get(), {3, nullptr, nullptr, 9}, 64, resource),
              Status::Unsupported);
    EXPECT_EQ(map_memory(device.get(), resource, 0, 8, address), Status::Unsupported);
    EXPECT_EQ(import_semaphore(device.get(), {3, nullptr, nullptr, 9}, resource),
              Status::Unsupported);
}
