/**************************************************************************/
/* level_zero_context.hpp                                                 */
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
 * @file level_zero_context.hpp
 * @brief Declares the Level Zero context that the devices of one driver share.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/result.hpp>

#include "event_pool.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Owns a context of the driver, so that one device waits for an event of another.
    class LevelZeroContext final
    {
        public:
            /// @brief Creates a context for every device of @p driver.
            [[nodiscard]] static Result<std::shared_ptr<LevelZeroContext>>
            open(std::shared_ptr<const LevelZeroApi> api, void* driver);

            LevelZeroContext(const LevelZeroContext&) = delete;
            LevelZeroContext& operator=(const LevelZeroContext&) = delete;
            LevelZeroContext(LevelZeroContext&&) = delete;
            LevelZeroContext& operator=(LevelZeroContext&&) = delete;
            ~LevelZeroContext();

            /// @brief Returns the functions of Level Zero.
            [[nodiscard]] const LevelZeroApi& api() const noexcept;

            /// @brief Returns the driver the context belongs to.
            [[nodiscard]] void* driver() const noexcept;

            /// @brief Returns the driver's handle of the context.
            [[nodiscard]] void* handle() const noexcept;

            /// @brief Returns the events of the context.
            [[nodiscard]] EventPool& events() noexcept;

        private:
            /// @brief Takes over @p handle, a context of @p driver.
            LevelZeroContext(std::shared_ptr<const LevelZeroApi> api, void* driver, void* handle);

            std::shared_ptr<const LevelZeroApi> api_;
            void* driver_;
            void* handle_;
            std::unique_ptr<EventPool> events_;
    };
} // namespace SushiSYCL::LevelZeroBackend
