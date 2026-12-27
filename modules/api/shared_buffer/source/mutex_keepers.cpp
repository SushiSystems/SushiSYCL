/**************************************************************************/
/* mutex_keepers.cpp                                                      */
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
 * @file mutex_keepers.cpp
 * @brief Implements how buffers with one mutex find one keeper.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/mutex_keepers.hpp>

#include <SushiSYCL/shared_buffer/mutex_keeper.hpp>

namespace SushiSYCL::Api
{
    std::shared_ptr<MutexKeeper> MutexKeepers::keeper_of(const HostMutexCallbacks& mutex)
    {
        if (mutex.mutex == nullptr)
        {
            return nullptr;
        }
        const std::scoped_lock lock(mutex_);
        std::erase_if(keepers_,
                      [](const auto& known)
                      {
                          return known.second.expired();
                      });
        std::weak_ptr<MutexKeeper>& known = keepers_[mutex.mutex];
        std::shared_ptr<MutexKeeper> keeper = known.lock();
        if (keeper == nullptr)
        {
            keeper = std::make_shared<MutexKeeper>(mutex);
            known = keeper;
        }
        return keeper;
    }
} // namespace SushiSYCL::Api
