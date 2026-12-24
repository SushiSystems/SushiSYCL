/**************************************************************************/
/* test_bare_cuda_path.cpp                                                */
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
 * @file test_bare_cuda_path.cpp
 * @brief Tests the calls the bare loop makes, over functions that stand in for the CUDA driver.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/launch/README.md
 */

#include "bare_cuda_path.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/cuda/driver_api.hpp>

#include <gtest/gtest.h>

using LaunchBenchmark::LaunchPath;
using LaunchBenchmark::open_bare_cuda_path;
using SushiSYCL::CudaBackend::CudaApi;
using SushiSYCL::CudaBackend::LoadedCudaApi;

namespace
{
    /// @brief Holds what the driver was asked.
    struct DriverRecord
    {
            int retained = -1;        /**< Is the device whose context was taken. */
            int released = -1;        /**< Is the device whose context was given back. */
            std::string code;         /**< Is the PTX that was loaded. */
            unsigned group_size = 0;  /**< Is the first size of the last group. */
            std::size_t argument = 0; /**< Counts the bytes of the last argument. */
            void* stream = nullptr;   /**< Is the stream of the last launch. */
            int synchronised = 0;     /**< Counts the waits. */
            int launch_error = 0;     /**< Is what a launch returns. */
    };

    /// @brief Returns the record of the running test.
    DriverRecord& record()
    {
        static DriverRecord instance;
        return instance;
    }

    /// @brief Stands for any object of the driver.
    int K_OBJECT = 0;

    /// @brief Returns a driver with two devices, whose UUIDs are all ones and all twos.
    LoadedCudaApi two_devices()
    {
        record() = {};
        auto api = std::make_shared<CudaApi>();
        api->init = [](unsigned)
        {
            return 0;
        };
        api->device_get_count = [](int* count)
        {
            *count = 2;
            return 0;
        };
        api->device_get = [](int* device, int ordinal)
        {
            *device = ordinal + 10;
            return 0;
        };
        api->device_get_uuid = [](std::array<std::uint8_t, 16>* uuid, int device)
        {
            uuid->fill(static_cast<std::uint8_t>(device - 9));
            return 0;
        };
        api->primary_context_retain = [](void** context, int device)
        {
            *context = &K_OBJECT;
            record().retained = device;
            return 0;
        };
        api->primary_context_release = [](int device)
        {
            record().released = device;
            return 0;
        };
        api->context_set_current = [](void*)
        {
            return 0;
        };
        api->module_load_data_ex = [](void** module, const void* image, unsigned, int*, void**)
        {
            *module = &K_OBJECT;
            record().code = static_cast<const char*>(image);
            return 0;
        };
        api->module_unload = [](void*)
        {
            return 0;
        };
        api->module_get_function = [](void** function, void*, const char*)
        {
            *function = &K_OBJECT;
            return 0;
        };
        api->stream_create = [](void** stream, unsigned)
        {
            *stream = &K_OBJECT;
            return 0;
        };
        api->stream_destroy = [](void*)
        {
            return 0;
        };
        api->stream_synchronize = [](void*)
        {
            ++record().synchronised;
            return 0;
        };
        api->launch_kernel = [](void*, unsigned, unsigned, unsigned, unsigned size, unsigned,
                                unsigned, unsigned, void* stream, void**, void** extra)
        {
            record().group_size = size;
            record().stream = stream;
            record().argument = *static_cast<std::size_t*>(extra[3]);
            return record().launch_error;
        };
        return {api, ""};
    }

    /// @brief Returns a UUID of sixteen times @p byte.
    std::array<std::uint8_t, 16> uuid_of(std::uint8_t byte)
    {
        std::array<std::uint8_t, 16> uuid{};
        uuid.fill(byte);
        return uuid;
    }
} // namespace

TEST(Small_BareCudaPath, ItTakesTheDeviceOfTheUuidAndGivesItBack)
{
    std::unique_ptr<LaunchPath> path = open_bare_cuda_path(two_devices(), {uuid_of(2), 32, 64});

    ASSERT_NE(path, nullptr);
    EXPECT_EQ(record().retained, 11);
    path.reset();
    EXPECT_EQ(record().released, 11);
}

TEST(Small_BareCudaPath, ItsKernelTakesTheArgumentTheLaunchPasses)
{
    const std::unique_ptr<LaunchPath> path =
        open_bare_cuda_path(two_devices(), {uuid_of(1), 40, 16});

    ASSERT_NE(path, nullptr);
    EXPECT_TRUE(path->launch());
    EXPECT_NE(record().code.find("object[40]"), std::string::npos);
    EXPECT_EQ(record().argument, 40U);
    EXPECT_EQ(record().group_size, 16U);
    EXPECT_EQ(record().stream, &K_OBJECT);
}

TEST(Small_BareCudaPath, AWaitSynchronisesItsStream)
{
    const std::unique_ptr<LaunchPath> path =
        open_bare_cuda_path(two_devices(), {uuid_of(1), 32, 64});

    ASSERT_NE(path, nullptr);
    EXPECT_TRUE(path->wait());
    EXPECT_EQ(record().synchronised, 1);
}

TEST(Small_BareCudaPath, ARefusedLaunchIsSaid)
{
    const std::unique_ptr<LaunchPath> path =
        open_bare_cuda_path(two_devices(), {uuid_of(1), 32, 64});

    ASSERT_NE(path, nullptr);
    record().launch_error = 1;
    EXPECT_FALSE(path->launch());
}

TEST(Small_BareCudaPath, ThereIsNoneWithoutADriverOrForAnotherDevice)
{
    EXPECT_EQ(open_bare_cuda_path({nullptr, "no driver"}, {uuid_of(1), 32, 64}), nullptr);
    EXPECT_EQ(open_bare_cuda_path(two_devices(), {uuid_of(3), 32, 64}), nullptr);
}
