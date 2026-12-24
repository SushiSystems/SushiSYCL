/**************************************************************************/
/* recording_driver.hpp                                                   */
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
 * @file recording_driver.hpp
 * @brief Declares a GPU driver for tests that writes its calls down and runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/gpu_driver/gpu_device.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>

#include "driver_record.hpp"
#include "recording_external_memory.hpp"
#include "recording_external_semaphores.hpp"
#include "recording_graphs.hpp"
#include "recording_peers.hpp"

/// @brief Answers from a `DriverRecord`.
class RecordingDriver final : public SushiSYCL::GpuBackend::GpuDriver
{
        using Status = SushiSYCL::Status;
        using StreamHandle = SushiSYCL::GpuBackend::StreamHandle;
        using EventHandle = SushiSYCL::GpuBackend::EventHandle;
        using ModuleHandle = SushiSYCL::GpuBackend::ModuleHandle;
        using FunctionHandle = SushiSYCL::GpuBackend::FunctionHandle;
        template <typename Value>
        using Result = SushiSYCL::Result<Value>;

    public:
        /// @brief Writes to @p record, which outlives the driver.
        explicit RecordingDriver(DriverRecord& record) : record_(record)
        {
        }

        ~RecordingDriver() override
        {
            record_.calls.emplace_back("close");
        }

        SushiSYCL::Runtime::GridLimits grid_limits() const noexcept override
        {
            return {{8, 8, 1000}, {~0ULL, ~0ULL, ~0ULL}};
        }

        Result<StreamHandle> create_stream() override
        {
            return record_.create<StreamHandle>("create_stream");
        }

        void destroy_stream(StreamHandle) noexcept override
        {
            static_cast<void>(record_.note("destroy_stream"));
        }

        Status synchronise(StreamHandle) override
        {
            return record_.note("synchronise");
        }

        Status launch(StreamHandle, const SushiSYCL::GpuBackend::GridLaunch& launch) override
        {
            record_.launch = launch;
            return record_.note("launch");
        }

        Status copy(StreamHandle, void*, const void*, std::size_t size) override
        {
            return record_.note("copy", " " + std::to_string(size));
        }

        Status copy_rows(StreamHandle, const SushiSYCL::GpuBackend::RowCopy& rows) override
        {
            record_.rows = rows;
            return record_.note("copy_rows", " " + std::to_string(rows.row_count) + "x" +
                                                 std::to_string(rows.row_size));
        }

        Status set(StreamHandle, void*, SushiSYCL::Runtime::SetPattern pattern,
                   std::size_t count) override
        {
            return record_.note("set",
                                " " + std::to_string(count) + "x" + std::to_string(pattern.size));
        }

        Status wait_for(StreamHandle, EventHandle) override
        {
            return record_.note("wait_for");
        }

        Status record(StreamHandle, EventHandle) override
        {
            return record_.note("record");
        }

        bool has_cooperative_launch() const noexcept override
        {
            return record_.launches_together;
        }

        Result<std::uint64_t>
        resident_groups(const SushiSYCL::GpuBackend::GridLaunch& launch) override
        {
            record_.launch = launch;
            return record_.resident_groups;
        }

        Status launch_together(StreamHandle,
                               const SushiSYCL::GpuBackend::GridLaunch& launch) override
        {
            record_.launch = launch;
            return record_.note("launch_together");
        }

        Result<EventHandle> create_event(SushiSYCL::Runtime::MarkerTiming) override
        {
            return record_.create<EventHandle>("create_event");
        }

        void destroy_event(EventHandle) noexcept override
        {
            static_cast<void>(record_.note("destroy_event"));
        }

        Result<bool> is_reached(EventHandle) override
        {
            return record_.is_event_reached;
        }

        Status wait(EventHandle) override
        {
            return record_.note("wait");
        }

        Result<float> milliseconds_between(EventHandle, EventHandle) override
        {
            return record_.milliseconds;
        }

        Result<void*> allocate(SushiSYCL::Runtime::MemoryKind, std::size_t size) override
        {
            return allocate_as("allocate", size);
        }

        Status release(SushiSYCL::Runtime::MemoryKind, void* block) override
        {
            return record_.note("release", offset_of(block));
        }

        bool has_ordered_memory() const noexcept override
        {
            return record_.has_memory_pools;
        }

        Result<void*> allocate_ordered(StreamHandle, std::size_t size) override
        {
            return allocate_as("allocate_ordered", size);
        }

        Status release_ordered(StreamHandle, void* block) override
        {
            return record_.note("release_ordered", offset_of(block));
        }

        std::vector<SushiSYCL::GpuBackend::CodeBytes>
        usable_code(const SushiSYCL::DeviceImage::Image& image) const override
        {
            std::vector<SushiSYCL::GpuBackend::CodeBytes> codes;
            for (const auto& target : image.targets)
            {
                for (const auto& payload : target.payloads)
                {
                    codes.push_back(payload.bytes);
                }
            }
            return codes;
        }

        Result<ModuleHandle> load_module(SushiSYCL::GpuBackend::CodeBytes code) override
        {
            const std::string text(reinterpret_cast<const char*>(code.data()), code.size());
            const Status status = record_.note("load_module", " " + text);
            if (status != Status::Ok || text == record_.refused_code)
            {
                return status == Status::Ok ? Status::Unsupported : status;
            }
            return static_cast<ModuleHandle>(++record_.last_handle);
        }

        void unload_module(ModuleHandle) noexcept override
        {
            static_cast<void>(record_.note("unload_module"));
        }

        Result<FunctionHandle> find_function(ModuleHandle, std::string_view name) override
        {
            return record_.create<FunctionHandle>("find_function", " " + std::string(name));
        }

        std::optional<std::size_t> argument_size(FunctionHandle) override
        {
            return record_.argument_size;
        }

        Result<SushiSYCL::Runtime::KernelFacts> describe(FunctionHandle) override
        {
            const Status status = record_.note("describe");
            if (status != Status::Ok)
            {
                return status;
            }
            return SushiSYCL::Runtime::KernelFacts{128, 0, 0, 0};
        }

        SushiSYCL::Runtime::ExternalMemoryCapability* external_memory() noexcept override
        {
            return record_.shares_with_others ? &external_memory_ : nullptr;
        }

        SushiSYCL::GpuBackend::ExternalSemaphoreCalls* external_semaphores() noexcept override
        {
            return record_.shares_with_others ? &external_semaphores_ : nullptr;
        }

        SushiSYCL::GpuBackend::PeerCalls* peers() noexcept override
        {
            return record_.shares_with_others ? &peers_ : nullptr;
        }

        SushiSYCL::GpuBackend::GraphCalls* graphs() noexcept override
        {
            return record_.has_graphs ? &graphs_ : nullptr;
        }

    private:
        /// @brief Returns a block 64 bytes behind the last one, or the failure of @p call.
        Result<void*> allocate_as(const std::string& call, std::size_t size)
        {
            const Status status = record_.note(call, " " + std::to_string(size));
            if (status != Status::Ok)
            {
                return status;
            }
            const auto start = reinterpret_cast<std::uintptr_t>(record_.memory.data());
            const std::size_t padding = (64 - start % 64) % 64;
            void* const block = record_.memory.data() + padding + record_.next_block;
            record_.next_block += 64;
            return block;
        }

        /// @brief Returns the place of @p block among the allocations, counted from 1.
        std::string offset_of(const void* block) const
        {
            const auto distance = static_cast<const std::byte*>(block) - record_.memory.data();
            return " " + std::to_string(distance / 64);
        }

        DriverRecord& record_;
        RecordingExternalMemory external_memory_{record_};
        RecordingExternalSemaphores external_semaphores_{record_};
        RecordingPeers peers_{record_};
        RecordingGraphs graphs_{record_};
};

/// @brief Returns an open context over a driver that writes to @p record.
inline std::unique_ptr<SushiSYCL::Runtime::Context> open_recorded(DriverRecord& record)
{
    SushiSYCL::GpuBackend::GpuDevice device(
        {},
        [&record]() -> SushiSYCL::Result<std::unique_ptr<SushiSYCL::GpuBackend::GpuDriver>>
        {
            return std::unique_ptr<SushiSYCL::GpuBackend::GpuDriver>(
                std::make_unique<RecordingDriver>(record));
        });
    return device.open_context().value();
}
