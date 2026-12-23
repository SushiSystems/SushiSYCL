/**************************************************************************/
/* retired_buffers.cpp                                                    */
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
 * @file retired_buffers.cpp
 * @brief Looks after the buffers nobody holds any more.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/retired_buffers.hpp>

#include <algorithm>
#include <iterator>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "shared_buffer_log_category.hpp"

namespace SushiSYCL::Api
{
    RetiredBuffers::~RetiredBuffers()
    {
        for (const std::unique_ptr<SharedBuffer>& buffer : buffers_)
        {
            buffer->wait_until_unused();
        }
    }

    void RetiredBuffers::retire(std::unique_ptr<SharedBuffer> buffer) noexcept
    {
        collect();
        try
        {
            if (buffer->is_unused())
            {
                return;
            }
            const std::scoped_lock lock(mutex_);
            buffers_.push_back(std::move(buffer));
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_WARN(K_SHARED_BUFFER_LOG_CATEGORY,
                        "no host memory to keep a buffer nobody holds; the calling thread waits "
                        "for its commands");
            buffer->wait_until_unused();
        }
    }

    void RetiredBuffers::collect() noexcept
    {
        try
        {
            // Destroying one runs code of the program, so it happens without the lock.
            const Buffers ended = take(
                [](SharedBuffer& buffer)
                {
                    return buffer.is_unused();
                });
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_WARN(K_SHARED_BUFFER_LOG_CATEGORY,
                        "no host memory to look for buffers nobody uses; they stay until the next "
                        "look");
        }
    }

    bool RetiredBuffers::collect_all() noexcept
    {
        try
        {
            const Buffers ending = take(
                [](SharedBuffer& buffer)
                {
                    return !buffer.is_held();
                });
            std::ranges::for_each(ending,
                                  [](const std::unique_ptr<SharedBuffer>& buffer)
                                  {
                                      buffer->wait_until_unused();
                                  });
            return !ending.empty();
        }
        catch (const std::bad_alloc&)
        {
            return false;
        }
    }

    template <typename Choice>
    RetiredBuffers::Buffers RetiredBuffers::take(const Choice& is_chosen)
    {
        const std::scoped_lock lock(mutex_);
        Buffers taken;
        taken.reserve(buffers_.size());
        const auto chosen =
            std::ranges::stable_partition(buffers_,
                                          [&is_chosen](const std::unique_ptr<SharedBuffer>& buffer)
                                          {
                                              return !is_chosen(*buffer);
                                          });
        std::ranges::move(chosen, std::back_inserter(taken));
        buffers_.erase(chosen.begin(), chosen.end());
        return taken;
    }
} // namespace SushiSYCL::Api
