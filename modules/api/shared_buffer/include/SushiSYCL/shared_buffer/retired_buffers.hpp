/**************************************************************************/
/* retired_buffers.hpp                                                    */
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
 * @file retired_buffers.hpp
 * @brief Keeps buffers nobody holds until their commands have ended.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

namespace SushiSYCL::Api
{
    /// @brief Destroys a buffer once its commands have ended, so that letting go of a buffer blocks
    /// nobody; any thread may call it.
    class RetiredBuffers final
    {
        public:
            RetiredBuffers() = default;
            RetiredBuffers(const RetiredBuffers&) = delete;
            RetiredBuffers& operator=(const RetiredBuffers&) = delete;
            RetiredBuffers(RetiredBuffers&&) = delete;
            RetiredBuffers& operator=(RetiredBuffers&&) = delete;

            /// @brief Waits for the commands of the buffers that are left.
            ~RetiredBuffers();

            /// @brief Takes @p buffer, and destroys it at once when its commands have ended.
            void retire(std::unique_ptr<SharedBuffer> buffer) noexcept;

            /// @brief Destroys the buffers whose commands have ended since.
            void collect() noexcept;

            /// @brief Waits for the buffers that wait for nothing the host has yet to do, and
            /// destroys them.
            /// @return Whether there was one.
            bool collect_all() noexcept;

        private:
            using Buffers = std::vector<std::unique_ptr<SharedBuffer>>;

            /// @brief Returns the buffers @p is_chosen names and forgets them.
            template <typename Choice>
            [[nodiscard]] Buffers take(const Choice& is_chosen);

            std::mutex mutex_;
            Buffers buffers_;
    };
} // namespace SushiSYCL::Api
