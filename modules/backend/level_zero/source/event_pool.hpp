/**************************************************************************/
/* event_pool.hpp                                                         */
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
 * @file event_pool.hpp
 * @brief Declares the events of one Level Zero context, each used again when nothing waits for it.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    struct EventUse;

    /// @brief Names one use of an event, also after the event is used again.
    struct EventTurn
    {
            const EventUse* use = nullptr; /**< Is the place of the event. */
            std::uint64_t turn = 0;        /**< Is EventUse::turn of that use. */
    };

    /**
     * @brief Holds an event for one use, in which one stream signals it once.
     *
     * An event must not be reset while a stream still waits for it. A stream that waits shares the
     * use until it signals an event itself, and that later event says when the wait is over.
     */
    struct EventUse
    {
            void* event = nullptr; /**< Is the event. */
            std::uint64_t* ticks =
                nullptr;            /**< Is where a timed marker writes the device's time. */
            std::uint64_t turn = 0; /**< Counts how often the event was used before. */
            bool is_given = false;  /**< Says a stream was told to signal it. */
            std::vector<EventTurn> waits_end; /**< Lists the events after which no wait is left. */
            EventUse* next = nullptr;         /**< Is the use given back after this one. */
    };

    /// @brief Gives out events; any thread may call it, and it outlives every use.
    class EventPool final
    {
        public:
            /// @brief Creates events in @p context.
            EventPool(const LevelZeroApi& api, void* context) noexcept;
            EventPool(const EventPool&) = delete;
            EventPool& operator=(const EventPool&) = delete;
            EventPool(EventPool&&) = delete;
            EventPool& operator=(EventPool&&) = delete;
            ~EventPool();

            /// @brief Returns an event nobody has signalled.
            [[nodiscard]] Result<std::shared_ptr<EventUse>> take();

            /// @brief Lets go of @p waits, for which one stream waited before it signalled @p later.
            Status end_waits(std::vector<std::shared_ptr<EventUse>>& waits, const EventUse& later);

        private:
            /// @brief Counts the events created at a time.
            static constexpr std::uint32_t K_BLOCK_EVENTS = 128;

            /// @brief Holds events created at a time and the memory of their times.
            struct Block
            {
                    void* pool = nullptr;           /**< Is the driver's pool. */
                    std::uint64_t* ticks = nullptr; /**< Points to one place per event. */
                    std::vector<std::unique_ptr<EventUse>> uses; /**< Holds the events so far. */
            };

            /// @brief Returns a use that was given back and is over, or null.
            [[nodiscard]] Result<EventUse*> take_old();

            /// @brief Returns whether @p use is signalled and no stream waits for it.
            [[nodiscard]] bool is_over(const EventUse& use) const;

            /// @brief Returns an event of the last block, making a block when it is full.
            [[nodiscard]] Result<EventUse*> take_new();

            /// @brief Adds a block without events.
            Status add_block();

            /// @brief Puts @p use behind the others that were given back.
            void give_back(EventUse* use) noexcept;

            const LevelZeroApi& api_;
            void* context_;
            std::mutex mutex_;
            std::vector<Block> blocks_;
            EventUse* first_ = nullptr;
            EventUse* last_ = nullptr;
    };
} // namespace SushiSYCL::LevelZeroBackend
