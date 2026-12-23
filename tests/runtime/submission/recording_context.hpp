/**************************************************************************/
/* recording_context.hpp                                                  */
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
 * @file recording_context.hpp
 * @brief Holds a context whose streams write down what they are given.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>

/// @brief Holds what a test decides about a context and what it sees of it.
struct Recording
{
        std::vector<std::string> calls;        /**< Lists what the streams were given, in order. */
        std::deque<SushiSYCL::Status> answers; /**< Answers the next commands; then `Ok`. */
        SushiSYCL::Status end = SushiSYCL::Status::Ok;      /**< Answers `synchronise`. */
        SushiSYCL::Status creation = SushiSYCL::Status::Ok; /**< Answers a request for a marker. */
        SushiSYCL::Status marker = SushiSYCL::Status::Ok;   /**< Answers a question to a marker. */
        bool is_reached = false; /**< Says whether the markers are reached. */
        int markers = 0;         /**< Counts the markers created. */
        int questions = 0;       /**< Counts the questions to markers and the waits for them. */
};

/// @brief Is reached when the recording says so.
class RecordingMarker final : public SushiSYCL::Runtime::Marker
{
    public:
        /// @brief Is the marker @p number of @p recording.
        RecordingMarker(Recording& recording, int number) : recording_(recording), number_(number)
        {
        }

        SushiSYCL::Result<bool> is_reached() const override
        {
            ++recording_.questions;
            if (recording_.marker != SushiSYCL::Status::Ok)
            {
                return recording_.marker;
            }
            return recording_.is_reached;
        }

        SushiSYCL::Status wait() const override
        {
            ++recording_.questions;
            return recording_.marker;
        }

        SushiSYCL::Result<std::chrono::nanoseconds>
        elapsed_since(const SushiSYCL::Runtime::Marker& earlier) const override
        {
            return std::chrono::nanoseconds(number_ -
                                            static_cast<const RecordingMarker&>(earlier).number_);
        }

        /// @brief Returns the number of the marker, counted from 1.
        [[nodiscard]] int number() const
        {
            return number_;
        }

    private:
        Recording& recording_;
        int number_;
};

/// @brief Writes each command down and answers as the recording says.
class RecordingStream final : public SushiSYCL::Runtime::Stream
{
    public:
        /// @brief Writes to @p recording.
        explicit RecordingStream(Recording& recording) : recording_(recording)
        {
        }

        SushiSYCL::Status launch(const SushiSYCL::Runtime::KernelLaunch& launch) override
        {
            return note("launch " + std::to_string(launch.global_range[2]));
        }

        SushiSYCL::Status copy(void* /*destination*/, const void* /*source*/,
                               std::size_t size) override
        {
            return note("copy " + std::to_string(size));
        }

        SushiSYCL::Status copy_strided(const SushiSYCL::Runtime::StridedCopy& copy) override
        {
            return note("copy rows " + std::to_string(copy.row_count));
        }

        SushiSYCL::Status set(void* /*destination*/, SushiSYCL::Runtime::SetPattern /*pattern*/,
                              std::size_t count) override
        {
            return note("set " + std::to_string(count));
        }

        SushiSYCL::Status wait_for(const SushiSYCL::Runtime::Marker& marker) override
        {
            return note("wait for " + number_of(marker));
        }

        SushiSYCL::Status record(SushiSYCL::Runtime::Marker& marker) override
        {
            return note("record " + number_of(marker));
        }

        SushiSYCL::Status synchronise() override
        {
            return recording_.end;
        }

    private:
        /// @brief Returns the number of @p marker as text.
        static std::string number_of(const SushiSYCL::Runtime::Marker& marker)
        {
            return std::to_string(static_cast<const RecordingMarker&>(marker).number());
        }

        /// @brief Writes @p call down and returns the next answer.
        SushiSYCL::Status note(std::string call)
        {
            recording_.calls.push_back(std::move(call));
            if (recording_.answers.empty())
            {
                return SushiSYCL::Status::Ok;
            }
            const SushiSYCL::Status answer = recording_.answers.front();
            recording_.answers.pop_front();
            return answer;
        }

        Recording& recording_;
};

/// @brief Creates streams and markers over one recording.
class RecordingContext final : public SushiSYCL::Runtime::Context
{
    public:
        SushiSYCL::Result<std::unique_ptr<SushiSYCL::Runtime::Stream>> create_stream() override
        {
            return std::unique_ptr<SushiSYCL::Runtime::Stream>(
                std::make_unique<RecordingStream>(recording));
        }

        SushiSYCL::Result<std::unique_ptr<SushiSYCL::Runtime::Marker>>
        create_marker(SushiSYCL::Runtime::MarkerTiming /*timing*/) override
        {
            if (recording.creation != SushiSYCL::Status::Ok)
            {
                return recording.creation;
            }
            return std::unique_ptr<SushiSYCL::Runtime::Marker>(
                std::make_unique<RecordingMarker>(recording, ++recording.markers));
        }

        SushiSYCL::Runtime::Memory& memory() noexcept override
        {
            std::terminate();
        }

        SushiSYCL::Runtime::ModuleCache& modules() noexcept override
        {
            std::terminate();
        }

        Recording recording;

    private:
        void* find_capability(std::string_view /*name*/) noexcept override
        {
            return nullptr;
        }
};

/// @brief Returns an untimed queue of @p context, of the backend numbered @p backend.
inline std::shared_ptr<SushiSYCL::Runtime::InOrderQueue> queue_of(RecordingContext& context,
                                                                  std::uint32_t backend = 1)
{
    return SushiSYCL::Runtime::InOrderQueue::create(context, backend,
                                                    SushiSYCL::Runtime::MarkerTiming::Untimed)
        .value();
}

/// @brief Is a copy of 4 bytes between places nobody reads.
inline constexpr SushiSYCL::Runtime::CopyCommand K_SOME_COMMAND{nullptr, nullptr, 4};
