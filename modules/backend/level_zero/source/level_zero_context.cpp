/**************************************************************************/
/* level_zero_context.cpp                                                 */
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
 * @file level_zero_context.cpp
 * @brief Creates and destroys the context the devices of a driver share.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_context.hpp"

#include <utility>

#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    Result<std::shared_ptr<LevelZeroContext>>
    LevelZeroContext::open(std::shared_ptr<const LevelZeroApi> api, void* driver)
    {
        const ContextDescription description;
        void* handle = nullptr;
        const Status status =
            checked("zeContextCreate", api->context_create(driver, &description, &handle));
        if (status != Status::Ok)
        {
            return status;
        }
        return std::shared_ptr<LevelZeroContext>(
            new LevelZeroContext(std::move(api), driver, handle));
    }

    LevelZeroContext::LevelZeroContext(std::shared_ptr<const LevelZeroApi> api, void* driver,
                                       void* handle)
        : api_(std::move(api)),
          driver_(driver),
          handle_(handle),
          events_(std::make_unique<EventPool>(*api_, handle))
    {
    }

    LevelZeroContext::~LevelZeroContext()
    {
        events_.reset();
        static_cast<void>(checked("zeContextDestroy", api_->context_destroy(handle_)));
    }

    const LevelZeroApi& LevelZeroContext::api() const noexcept
    {
        return *api_;
    }

    void* LevelZeroContext::driver() const noexcept
    {
        return driver_;
    }

    void* LevelZeroContext::handle() const noexcept
    {
        return handle_;
    }

    EventPool& LevelZeroContext::events() noexcept
    {
        return *events_;
    }
} // namespace SushiSYCL::LevelZeroBackend
