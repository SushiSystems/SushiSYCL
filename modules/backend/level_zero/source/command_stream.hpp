/**************************************************************************/
/* command_stream.hpp                                                     */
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
 * @file command_stream.hpp
 * @brief Declares an in-order command list and the events its commands wait for.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <memory>
#include <vector>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/status.hpp>

#include "event_pool.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Owns one immediate command list that runs its commands in order.
    class CommandStream final
    {
        public:
            /// @brief Takes over @p list, whose own events come from @p events.
            CommandStream(const LevelZeroApi& api, EventPool& events, void* list) noexcept;
            CommandStream(const CommandStream&) = delete;
            CommandStream& operator=(const CommandStream&) = delete;
            CommandStream(CommandStream&&) = delete;
            CommandStream& operator=(CommandStream&&) = delete;
            ~CommandStream();

            /// @brief Returns the command list.
            [[nodiscard]] void* list() const noexcept;

            /// @brief Holds the commands that follow until @p use is reached.
            Status wait_for(std::shared_ptr<EventUse> use);

            /// @brief Signals @p use behind the commands given so far, with the time if it is timed.
            Status signal(EventUse& use, Runtime::MarkerTiming timing);

            /// @brief Runs the filled list @p list behind the commands given so far; @p done is
            /// signalled at its end.
            Status run(void* list, EventUse& done);

            /// @brief Blocks the calling thread until every command given so far has ended.
            Status synchronise();

        private:
            /// @brief Counts the uses the stream keeps before it signals an event to let them go.
            static constexpr std::size_t K_MOST_WAITS = 64;

            /// @brief Notes that the stream signals @p use, which ends the waits so far.
            Status note_signal(EventUse& use);

            /// @brief Signals an event of its own, which ends the waits so far.
            Status let_go();

            const LevelZeroApi& api_;
            EventPool& events_;
            void* list_;
            std::vector<std::shared_ptr<EventUse>> waits_;
    };

    /// @brief Returns the stream @p handle names.
    [[nodiscard]] inline CommandStream& stream_of(GpuBackend::StreamHandle handle) noexcept
    {
        return *GpuBackend::object_of<CommandStream*>(handle);
    }
} // namespace SushiSYCL::LevelZeroBackend
