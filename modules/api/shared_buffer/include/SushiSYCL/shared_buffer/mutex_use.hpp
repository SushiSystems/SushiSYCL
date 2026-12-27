/**************************************************************************/
/* mutex_use.hpp                                                          */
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
 * @file mutex_use.hpp
 * @brief Declares the time in which a mutex of the program stays locked.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <memory>
#include <shared_mutex>
#include <utility>

#include <SushiSYCL/shared_buffer/mutex_keeper.hpp>

namespace SushiSYCL::Api
{
    /// @brief Keeps a mutex of the program locked while it lives, and the keeper of the mutex too.
    class MutexUse final
    {
        public:
            /// @brief Waits until the mutex of @p keeper is locked; for null there is none.
            explicit MutexUse(std::shared_ptr<MutexKeeper> keeper)
                : keeper_(std::move(keeper)),
                  use_(keeper_ == nullptr ? std::shared_lock<MutexKeeper>()
                                          : std::shared_lock<MutexKeeper>(*keeper_))
            {
            }

            MutexUse(const MutexUse&) = delete;
            MutexUse& operator=(const MutexUse&) = delete;
            MutexUse(MutexUse&&) noexcept = default;
            MutexUse& operator=(MutexUse&&) = delete;
            ~MutexUse() = default;

            /// @brief Returns whether there is a mutex.
            [[nodiscard]] bool has_mutex() const noexcept
            {
                return keeper_ != nullptr;
            }

        private:
            std::shared_ptr<MutexKeeper> keeper_;
            // It ends before the keeper is let go of.
            std::shared_lock<MutexKeeper> use_;
    };
} // namespace SushiSYCL::Api
