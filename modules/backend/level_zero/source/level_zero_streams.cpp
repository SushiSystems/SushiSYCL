/**************************************************************************/
/* level_zero_streams.cpp                                                 */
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
 * @file level_zero_streams.cpp
 * @brief Makes in-order command lists and gives them commands.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_streams.hpp"

#include <new>
#include <utility>

#include "command_stream.hpp"
#include "level_zero_errors.hpp"
#include "marker_event.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    using GpuBackend::EventHandle;
    using GpuBackend::StreamHandle;

    LevelZeroStreams::LevelZeroStreams(std::shared_ptr<LevelZeroContext> context, void* device,
                                       std::uint32_t queue_group,
                                       const Runtime::GridLimits& limits) noexcept
        : context_(std::move(context)), device_(device), queue_group_(queue_group), limits_(limits)
    {
    }

    Runtime::GridLimits LevelZeroStreams::grid_limits() const noexcept
    {
        return limits_;
    }

    Result<StreamHandle> LevelZeroStreams::create_stream()
    {
        const LevelZeroApi& api = context_->api();
        QueueDescription description;
        description.ordinal = queue_group_;
        description.flags = K_QUEUE_IN_ORDER;
        description.mode = K_QUEUE_ASYNCHRONOUS;
        void* list = nullptr;
        const Status status =
            call(api.list_create_immediate, context_->handle(), device_, &description, &list);
        if (status != Status::Ok)
        {
            return status;
        }
        auto* const stream = new (std::nothrow) CommandStream(api, context_->events(), list);
        if (stream == nullptr)
        {
            static_cast<void>(call(api.list_destroy, list));
            return Status::OutOfHostMemory;
        }
        return GpuBackend::handle_of<StreamHandle>(stream);
    }

    void LevelZeroStreams::destroy_stream(StreamHandle stream) noexcept
    {
        delete &stream_of(stream);
    }

    Status LevelZeroStreams::synchronise(StreamHandle stream)
    {
        return stream_of(stream).synchronise();
    }

    Status LevelZeroStreams::launch(StreamHandle stream, const GpuBackend::GridLaunch& launch)
    {
        return commands_of(stream).launch(launch);
    }

    Status LevelZeroStreams::copy(StreamHandle stream, void* destination, const void* source,
                                  std::size_t size)
    {
        return commands_of(stream).copy({destination, source, size});
    }

    Status LevelZeroStreams::copy_rows(StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        return commands_of(stream).copy_rows(rows);
    }

    Status LevelZeroStreams::set(StreamHandle stream, void* destination,
                                 Runtime::SetPattern pattern, std::size_t count)
    {
        return commands_of(stream).set({destination, pattern, count});
    }

    Status LevelZeroStreams::wait_for(StreamHandle stream, EventHandle event)
    {
        return event_of(event).hold(stream_of(stream), context_->events());
    }

    Status LevelZeroStreams::record(StreamHandle stream, EventHandle event)
    {
        return event_of(event).record(stream_of(stream));
    }

    ListCommands LevelZeroStreams::commands_of(StreamHandle stream) const noexcept
    {
        return {context_->api(), stream_of(stream).list()};
    }
} // namespace SushiSYCL::LevelZeroBackend
