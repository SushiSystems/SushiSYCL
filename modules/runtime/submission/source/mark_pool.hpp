/**************************************************************************/
/* mark_pool.hpp                                                          */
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
 * @file mark_pool.hpp
 * @brief Declares the records of a queue's marks.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/status/result.hpp>

#include "stream_mark_record.hpp"
#include "queue_progress.hpp"

namespace SushiSYCL::Runtime
{
    /**
     * @brief Hands out the records of one queue's marks and uses them again, the one longest free
     *        first.
     *
     * It lives as long as the queue or one of its marks does.
     */
    class MarkPool final
    {
        public:
            /// @brief Makes the markers in @p context, which outlives the pool and belongs to the
            /// backend numbered @p backend.
            MarkPool(Context& context, std::uint32_t backend, MarkerTiming timing) noexcept;

            /// @brief Returns a record whose marker may be recorded; one thread at a time calls it.
            [[nodiscard]] Result<StreamMarkRecord*> take();

            /// @brief Takes @p record back; any thread may call it.
            void give_back(StreamMarkRecord& record) noexcept;

            /// @brief Returns the number of the backend whose streams wait for the markers.
            [[nodiscard]] std::uint32_t backend() const noexcept;

            /// @brief Returns how far the queue has come.
            [[nodiscard]] QueueProgress& progress() noexcept;

        private:
            /// @brief Returns the record longest free, or null.
            [[nodiscard]] StreamMarkRecord* oldest_free() const noexcept;

            /// @brief Takes the record longest free out of the list.
            /// @pre There is one.
            StreamMarkRecord* pop_free() noexcept;

            /// @brief Returns a new record with a marker of its own.
            [[nodiscard]] Result<StreamMarkRecord*> create();

            Context& context_;
            std::uint32_t backend_;
            MarkerTiming timing_;
            QueueProgress progress_;
            std::vector<std::unique_ptr<StreamMarkRecord>> records_;
            mutable std::mutex free_mutex_;
            StreamMarkRecord* first_free_ = nullptr;
            StreamMarkRecord* last_free_ = nullptr;
    };
} // namespace SushiSYCL::Runtime
