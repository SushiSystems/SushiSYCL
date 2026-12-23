/**************************************************************************/
/* counting_context.hpp                                                   */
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
 * @file counting_context.hpp
 * @brief Holds a context that counts its allocations and runs no command.
 * @author Mustafa Garip
 * @see tests/runtime/usm/README.md
 */

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <string_view>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/usm/ordered_memory.hpp>

/// @brief Holds what a test decides about a context and what it sees of it.
struct Counts
{
        int live = 0;              /**< Counts the allocations not freed yet. */
        int most_live = 1000;      /**< Bounds them; one more finds no memory. */
        int ordered = 0;           /**< Counts the allocations made in a stream's order. */
        int waits = 0;             /**< Counts the waits for markers and for the stream's end. */
        bool is_reached = false;   /**< Says whether the markers are reached. */
        bool makes_markers = true; /**< Says whether there are markers. */
        std::byte memory{};        /**< Stands for every allocation. */
};

/// @brief Is reached when the counts say so.
class CountingMarker final : public SushiSYCL::Runtime::Marker
{
    public:
        /// @brief Asks @p counts.
        explicit CountingMarker(Counts& counts) : counts_(counts)
        {
        }

        SushiSYCL::Result<bool> is_reached() const override
        {
            return counts_.is_reached;
        }

        SushiSYCL::Status wait() const override
        {
            ++counts_.waits;
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Result<std::chrono::nanoseconds>
        elapsed_since(const SushiSYCL::Runtime::Marker& /*earlier*/) const override
        {
            return SushiSYCL::Status::Unsupported;
        }

    private:
        Counts& counts_;
};

/// @brief Takes every command and runs none; a launch is refused.
class CountingStream final : public SushiSYCL::Runtime::Stream
{
    public:
        /// @brief Counts its waits in @p counts.
        explicit CountingStream(Counts& counts) : counts_(counts)
        {
        }

        SushiSYCL::Status launch(const SushiSYCL::Runtime::KernelLaunch& /*launch*/) override
        {
            return SushiSYCL::Status::BackendFailure;
        }

        SushiSYCL::Status copy(void* /*destination*/, const void* /*source*/,
                               std::size_t /*size*/) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status copy_strided(const SushiSYCL::Runtime::StridedCopy& /*copy*/) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status set(void* /*destination*/, SushiSYCL::Runtime::SetPattern /*pattern*/,
                              std::size_t /*count*/) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status wait_for(const SushiSYCL::Runtime::Marker& /*marker*/) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status record(SushiSYCL::Runtime::Marker& /*marker*/) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status synchronise() override
        {
            ++counts_.waits;
            return SushiSYCL::Status::Ok;
        }

    private:
        Counts& counts_;
};

/// @brief Counts what it allocates; it hands out memory nobody may write to.
class CountingContext final : public SushiSYCL::Runtime::Context,
                              public SushiSYCL::Runtime::Memory,
                              public SushiSYCL::Runtime::OrderedMemoryCapability
{
    public:
        /// @brief Has ordered memory when @p has_ordered_memory says so.
        explicit CountingContext(bool has_ordered_memory = false)
            : has_ordered_memory_(has_ordered_memory)
        {
        }

        SushiSYCL::Result<std::unique_ptr<SushiSYCL::Runtime::Stream>> create_stream() override
        {
            return std::unique_ptr<SushiSYCL::Runtime::Stream>(
                std::make_unique<CountingStream>(counts));
        }

        SushiSYCL::Result<std::unique_ptr<SushiSYCL::Runtime::Marker>>
        create_marker(SushiSYCL::Runtime::MarkerTiming /*timing*/) override
        {
            if (!counts.makes_markers)
            {
                return SushiSYCL::Status::OutOfHostMemory;
            }
            return std::unique_ptr<SushiSYCL::Runtime::Marker>(
                std::make_unique<CountingMarker>(counts));
        }

        SushiSYCL::Runtime::Memory& memory() noexcept override
        {
            return *this;
        }

        SushiSYCL::Runtime::ModuleCache& modules() noexcept override
        {
            std::terminate();
        }

        SushiSYCL::Result<void*> allocate(SushiSYCL::Runtime::MemoryKind /*kind*/,
                                          std::size_t /*size*/, std::size_t /*alignment*/) override
        {
            if (counts.live == counts.most_live)
            {
                return SushiSYCL::Status::OutOfDeviceMemory;
            }
            ++counts.live;
            return static_cast<void*>(&counts.memory);
        }

        SushiSYCL::Status release(void* /*pointer*/) override
        {
            --counts.live;
            return SushiSYCL::Status::Ok;
        }

        std::optional<SushiSYCL::Runtime::PointerInfo> describe(const void* pointer) const override
        {
            return SushiSYCL::Runtime::PointerInfo{SushiSYCL::Runtime::MemoryKind::Shared, pointer,
                                                   1};
        }

        SushiSYCL::Result<void*> allocate(SushiSYCL::Runtime::Stream& /*stream*/,
                                          std::size_t /*size*/, std::size_t /*alignment*/) override
        {
            ++counts.ordered;
            return static_cast<void*>(&counts.memory);
        }

        SushiSYCL::Status release(SushiSYCL::Runtime::Stream& /*stream*/,
                                  void* /*pointer*/) override
        {
            --counts.ordered;
            return SushiSYCL::Status::Ok;
        }

        Counts counts;

    private:
        void* find_capability(std::string_view name) noexcept override
        {
            return has_ordered_memory_ && name == K_CAPABILITY_NAME
                       ? static_cast<SushiSYCL::Runtime::OrderedMemoryCapability*>(this)
                       : nullptr;
        }

        bool has_ordered_memory_;
};

/// @brief Returns an untimed queue of @p context.
inline std::shared_ptr<SushiSYCL::Runtime::InOrderQueue> queue_of(CountingContext& context)
{
    return SushiSYCL::Runtime::InOrderQueue::create(context, 1,
                                                    SushiSYCL::Runtime::MarkerTiming::Untimed)
        .value();
}
