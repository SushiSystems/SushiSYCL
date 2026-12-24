/**************************************************************************/
/* retired_objects.hpp                                                    */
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
 * @file retired_objects.hpp
 * @brief Declares the place where objects nobody holds stay until the device has done with them.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <list>
#include <memory>
#include <mutex>

#include <SushiSYCL/shared_queue/drain_state.hpp>
#include <SushiSYCL/shared_queue/drainable.hpp>

namespace SushiSYCL::Api
{
    /// @brief Destroys an object once the device has done with it, so that letting go of one blocks
    /// nobody; any thread may call it.
    class RetiredObjects final
    {
        public:
            RetiredObjects() = default;
            RetiredObjects(const RetiredObjects&) = delete;
            RetiredObjects& operator=(const RetiredObjects&) = delete;
            RetiredObjects(RetiredObjects&&) = delete;
            RetiredObjects& operator=(RetiredObjects&&) = delete;

            /// @brief Waits for the objects that are left and for those their ends retire.
            ~RetiredObjects();

            /// @brief Takes @p object, and destroys it at once when the device has done with it.
            void retire(std::unique_ptr<Drainable> object) noexcept;

            /// @brief Destroys the objects the device has done with since.
            void collect() noexcept;

            /// @brief Waits for the objects that need nothing the host has yet to do, and destroys
            /// them.
            /// @return Whether there was one.
            bool collect_all() noexcept;

        private:
            using Objects = std::list<std::unique_ptr<Drainable>>;

            /// @brief Returns the objects whose state is @p latest or an earlier one, and forgets
            /// them.
            [[nodiscard]] Objects take(DrainState latest) noexcept;

            std::mutex mutex_;
            Objects objects_;
    };
} // namespace SushiSYCL::Api
