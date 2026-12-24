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
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/gpu_driver/gpu_device.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>

/// @brief Holds what a test reads after the driver is gone, and what the driver answers.
struct DriverRecord
{
        std::vector<std::string> calls; /**< Lists the calls in order. */
        std::map<std::string, SushiSYCL::Status>
            failures;                             /**< Names the calls that fail, and how. */
        SushiSYCL::GpuBackend::GridLaunch launch; /**< Is the last launch. */
        SushiSYCL::GpuBackend::RowCopy rows;      /**< Is the last copy of rows. */
        std::vector<std::byte> memory = std::vector<std::byte>(4096); /**< Serves allocations. */
        std::size_t next_block = 64;              /**< Is where the next one starts. */
        float milliseconds = 0;                   /**< Is the time between any two events. */
        bool has_memory_pools = true;             /**< Says there is ordered memory. */
        bool launches_together = true;            /**< Says groups can run at once. */
        std::uint64_t resident_groups = 8;        /**< Is how many of them do. */
        bool is_event_reached = true;             /**< Answers for every event. */
        std::optional<std::size_t> argument_size; /**< Is what every kernel takes. */
        std::string refused_code = "refused";     /**< Is code no device of the test runs. */
};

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
            return create<StreamHandle>("create_stream");
        }

        void destroy_stream(StreamHandle) noexcept override
        {
            static_cast<void>(note("destroy_stream"));
        }

        Status synchronise(StreamHandle) override
        {
            return note("synchronise");
        }

        Status launch(StreamHandle, const SushiSYCL::GpuBackend::GridLaunch& launch) override
        {
            record_.launch = launch;
            return note("launch");
        }

        Status copy(StreamHandle, void*, const void*, std::size_t size) override
        {
            return note("copy", " " + std::to_string(size));
        }

        Status copy_rows(StreamHandle, const SushiSYCL::GpuBackend::RowCopy& rows) override
        {
            record_.rows = rows;
            return note("copy_rows",
                        " " + std::to_string(rows.row_count) + "x" + std::to_string(rows.row_size));
        }

        Status set(StreamHandle, void*, SushiSYCL::Runtime::SetPattern pattern,
                   std::size_t count) override
        {
            return note("set", " " + std::to_string(count) + "x" + std::to_string(pattern.size));
        }

        Status wait_for(StreamHandle, EventHandle) override
        {
            return note("wait_for");
        }

        Status record(StreamHandle, EventHandle) override
        {
            return note("record");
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
            return note("launch_together");
        }

        Result<EventHandle> create_event(SushiSYCL::Runtime::MarkerTiming) override
        {
            return create<EventHandle>("create_event");
        }

        void destroy_event(EventHandle) noexcept override
        {
            static_cast<void>(note("destroy_event"));
        }

        Result<bool> is_reached(EventHandle) override
        {
            return record_.is_event_reached;
        }

        Status wait(EventHandle) override
        {
            return note("wait");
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
            return note("release", offset_of(block));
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
            return note("release_ordered", offset_of(block));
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
            const Status status = note("load_module", " " + text);
            if (status != Status::Ok || text == record_.refused_code)
            {
                return status == Status::Ok ? Status::Unsupported : status;
            }
            return static_cast<ModuleHandle>(++last_handle_);
        }

        void unload_module(ModuleHandle) noexcept override
        {
            static_cast<void>(note("unload_module"));
        }

        Result<FunctionHandle> find_function(ModuleHandle, std::string_view name) override
        {
            return create<FunctionHandle>("find_function", " " + std::string(name));
        }

        std::optional<std::size_t> argument_size(FunctionHandle) override
        {
            return record_.argument_size;
        }

        Result<SushiSYCL::Runtime::KernelFacts> describe(FunctionHandle) override
        {
            const Status status = note("describe");
            if (status != Status::Ok)
            {
                return status;
            }
            return SushiSYCL::Runtime::KernelFacts{128, 0, 0, 0};
        }

    private:
        /// @brief Writes @p call down and returns how it ends.
        Status note(const std::string& call, const std::string& details = {})
        {
            record_.calls.push_back(call + details);
            const auto failure = record_.failures.find(call);
            return failure == record_.failures.end() ? Status::Ok : failure->second;
        }

        /// @brief Writes @p call down and returns a new handle or its failure.
        template <typename Handle>
        Result<Handle> create(const std::string& call, const std::string& details = {})
        {
            const Status status = note(call, details);
            if (status != Status::Ok)
            {
                return status;
            }
            return static_cast<Handle>(++last_handle_);
        }

        /// @brief Returns a block 64 bytes behind the last one, or the failure of @p call.
        Result<void*> allocate_as(const std::string& call, std::size_t size)
        {
            const Status status = note(call, " " + std::to_string(size));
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
        std::uintptr_t last_handle_ = 0;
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
