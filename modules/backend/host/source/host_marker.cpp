/**************************************************************************/
/* host_marker.cpp                                                        */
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
 * @file host_marker.cpp
 * @brief Defines a point in the order of a host stream.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_marker.hpp"

#include <utility>

namespace SushiSYCL::HostBackend
{
    HostMarker::HostMarker(Runtime::MarkerTiming timing) : timing_(timing)
    {
    }

    Result<bool> HostMarker::is_reached() const
    {
        return progress_ == nullptr || progress_->has_reached(count_);
    }

    Status HostMarker::wait() const
    {
        if (progress_ != nullptr)
        {
            progress_->wait_until(count_);
        }
        return Status::Ok;
    }

    Result<std::chrono::nanoseconds> HostMarker::elapsed_since(const Runtime::Marker& earlier) const
    {
        const Result<const HostMarker*> start = earlier.as_own<HostMarker>();
        if (!start)
        {
            return start.status();
        }
        const std::shared_ptr<MarkerTime>& start_time = start.value()->time_;
        if (time_ == nullptr || start_time == nullptr)
        {
            return Status::Unsupported;
        }
        return std::chrono::duration_cast<std::chrono::nanoseconds>(*time_ - *start_time);
    }

    Result<std::chrono::steady_clock::time_point> HostMarker::reached_at() const
    {
        if (time_ == nullptr)
        {
            return Status::Unsupported;
        }
        return *time_;
    }

    std::shared_ptr<MarkerTime> HostMarker::create_time() const
    {
        return timing_ == Runtime::MarkerTiming::Timed ? std::make_shared<MarkerTime>() : nullptr;
    }

    void HostMarker::move_to(std::shared_ptr<StreamProgress> progress, std::uint64_t count,
                             std::shared_ptr<MarkerTime> time) noexcept
    {
        progress_ = std::move(progress);
        count_ = count;
        time_ = std::move(time);
    }

    const std::shared_ptr<StreamProgress>& HostMarker::progress() const noexcept
    {
        return progress_;
    }

    std::uint64_t HostMarker::count() const noexcept
    {
        return count_;
    }
} // namespace SushiSYCL::HostBackend
