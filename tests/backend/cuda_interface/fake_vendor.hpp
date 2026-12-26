/**************************************************************************/
/* fake_vendor.hpp                                                        */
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
 * @file fake_vendor.hpp
 * @brief Declares a vendor of its own over the driver that records its calls.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/driver_graphs.hpp>
#include <SushiSYCL/cuda_interface/driver_modules.hpp>
#include <SushiSYCL/cuda_interface/driver_streams.hpp>
#include <SushiSYCL/cuda_interface/open_device.hpp>
#include <SushiSYCL/cuda_interface/shared_parts.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>
#include <SushiSYCL/status/status.hpp>

#include "backend/fake_driver.hpp"

/// @brief Holds the launch of a node of the fake vendor.
struct FakeKernelNode
{
        void* function = nullptr;         /**< Is the kernel. */
        std::array<unsigned, 3> counts{}; /**< Counts the groups. */
        std::array<unsigned, 3> sizes{};  /**< Counts the work-items of a group. */
        unsigned shared_bytes = 0;        /**< Counts the bytes a group shares. */
        void** extra = nullptr;           /**< Describes the kernel object. */
};

/// @brief Names the types of the fake vendor.
struct FakeTypes
{
        using Address = std::uintptr_t;    /**< Is a number, as with CUDA. */
        using Word = unsigned;             /**< Is a value of 32 bits. */
        using Peer = int;                  /**< Is the number of the device, as with HIP. */
        using KernelNode = FakeKernelNode; /**< Is the launch of a node. */
};

/// @brief Holds the functions of the fake vendor, which has none of its own.
using FakeApi = SushiSYCL::CudaInterface::DriverFunctions<FakeTypes>;

/// @brief Numbers the properties of a device of the fake vendor.
enum class FakeAttribute : int
{
    GroupItems,          /**< Counts the work-items of the largest group. */
    GroupSizeX,          /**< Is the largest group along the fastest dimension. */
    GroupSizeY,          /**< Is the largest group along the middle dimension. */
    GroupSizeZ,          /**< Is the largest group along the slowest dimension. */
    LocalMemory,         /**< Counts the bytes of local memory. */
    ComputeUnits,        /**< Counts the processors. */
    CorrectsErrors,      /**< Says that the memory corrects errors. */
    ClockRate,           /**< Is the clock in kilohertz. */
    MemoryClockRate,     /**< Is the clock of the memory in kilohertz. */
    MemoryBusWidth,      /**< Is the bus to the memory in bits. */
    CacheSize,           /**< Counts the bytes of the cache. */
    IsIntegrated,        /**< Says that the memory is the host's. */
    HasManagedMemory,    /**< Says that shared memory exists. */
    HasConcurrentAccess, /**< Says that host and device may use it at once. */
    HasHostAtomics,      /**< Says that the atomics of both agree. */
    ReachesSystemMemory, /**< Says that the device reaches memory of the system. */
    LaunchesTogether,    /**< Says that groups may wait for each other. */
    HasMemoryPools,      /**< Says that allocations can be commands. */
};

/// @brief Holds the state of the running test.
struct FakeRecord : FakeDriverRecord<FakeTypes>
{
        int current = -1; /**< Is the device whose context is current. */
};

/// @brief Returns the record of the running test.
inline FakeRecord& fake_record()
{
    static FakeRecord record;
    return record;
}

/// @brief Is the context of a device, whose number stands for it.
class FakeContext final
{
    public:
        /// @brief Names the context of @p device.
        FakeContext(const FakeApi& /*api*/, int device) noexcept : device_(device)
        {
        }

        /// @brief Returns the device whose context is current.
        [[nodiscard]] static int current(const FakeApi& /*api*/) noexcept
        {
            return fake_record().current;
        }

        /// @brief Makes the context of @p previous current again.
        static void restore(const FakeApi& /*api*/, int previous) noexcept
        {
            fake_record().current = previous;
        }

        /// @brief Opens the context.
        SushiSYCL::Status open()
        {
            return enter();
        }

        /// @brief Makes the context current, unless the test forbids it.
        SushiSYCL::Status enter() const
        {
            if (fake_record().answer("enter") != 0)
            {
                return SushiSYCL::Status::DeviceLost;
            }
            fake_record().current = device_;
            return SushiSYCL::Status::Ok;
        }

        /// @brief Returns the number of the device.
        [[nodiscard]] int handle() const noexcept
        {
            return device_;
        }

    private:
        int device_;
};

/// @brief Is the vendor of the tests.
struct FakeVendor
{
        using Api = FakeApi;             /**< Holds the functions. */
        using Attribute = FakeAttribute; /**< Numbers the properties of a device. */
        using Context = FakeContext;     /**< Is what a call has to be made in. */

        static constexpr std::string_view K_NAME = "Fake"; /**< Names the GPUs. */
        static constexpr std::uintptr_t K_LAUNCH_END = 9;  /**< Ends the options of a launch. */
        static constexpr int K_PEER_ATOMICS = 5;           /**< Asks for atomics on a peer. */
};

/// @brief Is an open device of the fake vendor.
using FakeDevice = SushiSYCL::CudaInterface::OpenDevice<FakeVendor>;

/// @brief Adds copies that do nothing to the shared streams.
class FakeStreams final : public SushiSYCL::CudaInterface::DriverStreams<FakeVendor>
{
    public:
        /// @brief Calls the driver through @p device.
        explicit FakeStreams(std::shared_ptr<const FakeDevice> device) noexcept
            : DriverStreams(std::move(device), {})
        {
        }

        SushiSYCL::Status copy(SushiSYCL::GpuBackend::StreamHandle /*stream*/, void* /*to*/,
                               const void* /*from*/, std::size_t /*size*/) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status copy_rows(SushiSYCL::GpuBackend::StreamHandle /*stream*/,
                                    const SushiSYCL::GpuBackend::RowCopy& /*rows*/) override
        {
            return SushiSYCL::Status::Ok;
        }
};

/// @brief Clears the record and returns the functions that write to it.
inline std::shared_ptr<const FakeApi> fake_api()
{
    fake_record() = {};
    fake_record().peer_atomics = FakeVendor::K_PEER_ATOMICS;
    auto api = std::make_shared<FakeApi>();
    add_fake_functions<fake_record>(*api);
    return api;
}

/// @brief Opens a device of the fake vendor for each test.
class Small_CudaInterface : public testing::Test
{
    protected:
        std::shared_ptr<const FakeApi> api_ = fake_api();
        std::shared_ptr<const FakeDevice> device_ = FakeDevice::open(api_, 0).value();
        SushiSYCL::GpuBackend::GpuDriver driver_ =
            SushiSYCL::CudaInterface::shared_parts<FakeVendor>(device_);
        SushiSYCL::GpuBackend::StreamHandle stream_{};
};

/// @brief Returns a launch of 1, 2 and 3 groups of 4, 5 and 6 work-items over @p argument.
[[nodiscard]] inline SushiSYCL::GpuBackend::GridLaunch launch_over(const std::byte* argument,
                                                                  std::size_t size)
{
    SushiSYCL::GpuBackend::GridLaunch launch;
    launch.counts = {1, 2, 3};
    launch.sizes = {4, 5, 6};
    launch.argument = argument;
    launch.argument_size = size;
    launch.dynamic_local_size = 7;
    return launch;
}

/// @brief Is what the driver is told of a launch by launch_over.
inline constexpr std::array<unsigned, 7> K_FASTEST_FIRST{3, 2, 1, 6, 5, 4, 7};
