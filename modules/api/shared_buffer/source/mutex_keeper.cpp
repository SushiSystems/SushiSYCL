/**************************************************************************/
/* mutex_keeper.cpp                                                       */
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
 * @file mutex_keeper.cpp
 * @brief Implements the thread that holds a mutex of the program.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/mutex_keeper.hpp>

#include <SushiSYCL/shared_buffer/earlier_users.hpp>
#include <SushiSYCL/shared_buffer/guarded_data.hpp>

namespace SushiSYCL::Api
{
    MutexKeeper::MutexKeeper(const HostMutexCallbacks& mutex)
        : mutex_(mutex), thread_(&MutexKeeper::work, this)
    {
    }

    MutexKeeper::~MutexKeeper()
    {
        {
            const std::scoped_lock state(state_);
            is_stopping_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }

    void MutexKeeper::add(GuardedData& data)
    {
        const std::scoped_lock state(state_);
        guarded_.push_back(&data);
    }

    void MutexKeeper::remove(GuardedData& data)
    {
        const std::scoped_lock state(state_);
        std::erase(guarded_, &data);
    }

    void MutexKeeper::lock_shared()
    {
        std::unique_lock state(state_);
        ++open_uses_;
        ++begun_uses_;
        changed_.notify_all();
        changed_.wait(state,
                      [this]
                      {
                          return is_locked_;
                      });
    }

    void MutexKeeper::unlock_shared()
    {
        {
            const std::scoped_lock state(state_);
            --open_uses_;
        }
        changed_.notify_all();
    }

    void MutexKeeper::work() noexcept
    {
        std::unique_lock state(state_);
        for (;;)
        {
            changed_.wait(state,
                          [this]
                          {
                              return open_uses_ != 0 || is_stopping_;
                          });
            if (open_uses_ == 0)
            {
                return;
            }
            // The program may hold its mutex for long, and others go on meanwhile.
            state.unlock();
            mutex_.lock(mutex_.mutex);
            state.lock();
            is_locked_ = true;
            changed_.notify_all();
            wait_until_unused(state);
            for (GuardedData* const data : guarded_)
            {
                data->hand_over();
            }
            is_locked_ = false;
            mutex_.unlock(mutex_.mutex);
        }
    }

    void MutexKeeper::wait_until_unused(std::unique_lock<std::mutex>& state)
    {
        std::uint64_t seen = 0;
        do
        {
            changed_.wait(state,
                          [this]
                          {
                              return open_uses_ == 0;
                          });
            seen = begun_uses_;
            {
                // Letting go of a user may run code of the program, so it follows the unlocking.
                EarlierUsers users;
                for (GuardedData* const data : guarded_)
                {
                    data->list_users(users);
                }
                state.unlock();
                static_cast<void>(users.wait_for_data());
            }
            state.lock();
        } while (seen != begun_uses_);
    }
} // namespace SushiSYCL::Api
