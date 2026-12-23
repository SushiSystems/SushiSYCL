/**************************************************************************/
/* host_mark_record.cpp                                                   */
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
 * @file host_mark_record.cpp
 * @brief Implements the point that the host reaches itself.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include "host_mark_record.hpp"

#include <memory>
#include <utility>

namespace SushiSYCL::Runtime
{
    HostMarkRecord::HostMarkRecord(std::vector<Mark> behind) : behind_(std::move(behind))
    {
        run = std::make_shared<FailureCell>();
        gate.close();
    }

    Status HostMarkRecord::wait()
    {
        return run->status();
    }

    Result<bool> HostMarkRecord::is_reached()
    {
        return true;
    }

    const Marker* HostMarkRecord::marker() const noexcept
    {
        return nullptr;
    }

    std::optional<Status> HostMarkRecord::put_ahead_of(Stream& /*stream*/,
                                                       std::uint32_t /*backend*/) const
    {
        return Status::Ok;
    }

    bool HostMarkRecord::has_passed() const noexcept
    {
        return gate.is_open();
    }

    bool HostMarkRecord::belongs_to(const MarkPool& /*pool*/) const noexcept
    {
        return false;
    }

    void HostMarkRecord::list_blockers(std::vector<Mark>& blockers) const
    {
        const std::scoped_lock lock(mutex_);
        blockers.insert(blockers.end(), behind_.begin(), behind_.end());
    }

    void HostMarkRecord::retire() noexcept
    {
        delete this;
    }

    void HostMarkRecord::reach(Status failure) noexcept
    {
        if (failure != Status::Ok)
        {
            run->fail(failure, 0);
        }
        run->end();
        // A chain of points would otherwise keep all of its earlier points alive.
        std::vector<Mark> passed;
        {
            const std::scoped_lock lock(mutex_);
            passed.swap(behind_);
        }
        passed.clear();
        gate.open();
    }
} // namespace SushiSYCL::Runtime
