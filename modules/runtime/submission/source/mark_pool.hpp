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

#include "mark_record.hpp"

namespace SushiSYCL::Runtime
{
    /// @brief Hands out records and uses them again, the one longest free first.
    class MarkPool final
    {
        public:
            /// @brief Makes the markers in @p context, which outlives the pool.
            MarkPool(Context& context, MarkerTiming timing) noexcept;

            /**
             * @brief Returns a record whose marker may be recorded.
             *
             * One thread at a time calls it.
             *
             * @param completed The number of the queue's last command known to have ended.
             */
            [[nodiscard]] Result<MarkRecord*> take(std::uint64_t completed);

            /// @brief Takes @p record back; any thread may call it.
            void give_back(MarkRecord& record) noexcept;

        private:
            /// @brief Returns the record longest free, or null.
            [[nodiscard]] MarkRecord* oldest_free() const noexcept;

            /// @brief Takes the record longest free out of the list.
            /// @pre There is one.
            MarkRecord* pop_free() noexcept;

            /// @brief Returns a new record with a marker of its own.
            [[nodiscard]] Result<MarkRecord*> create();

            Context& context_;
            MarkerTiming timing_;
            std::vector<std::unique_ptr<MarkRecord>> records_;
            mutable std::mutex free_mutex_;
            MarkRecord* first_free_ = nullptr;
            MarkRecord* last_free_ = nullptr;
    };
} // namespace SushiSYCL::Runtime
