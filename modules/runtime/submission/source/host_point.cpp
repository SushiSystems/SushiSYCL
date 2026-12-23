/**************************************************************************/
/* host_point.cpp                                                         */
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
 * @file host_point.cpp
 * @brief Implements a point that the host reaches.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/host_point.hpp>

#include <memory>
#include <new>
#include <utility>

#include "host_mark_record.hpp"

namespace SushiSYCL::Runtime
{
    Result<HostPoint> HostPoint::create(std::vector<Mark> behind)
    {
        try
        {
            HostMarkRecord* const record =
                std::make_unique<HostMarkRecord>(std::move(behind)).release();
            return HostPoint(*record, Mark(*record));
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    HostPoint::HostPoint(HostMarkRecord& record, const Mark& mark) noexcept
        : record_(&record), mark_(mark)
    {
    }

    HostPoint::HostPoint(HostPoint&& other) noexcept
        : record_(std::exchange(other.record_, nullptr)), mark_(std::move(other.mark_))
    {
    }

    HostPoint::~HostPoint()
    {
        if (record_ != nullptr)
        {
            reach(Status::Ok);
        }
    }

    const Mark& HostPoint::mark() const noexcept
    {
        return mark_;
    }

    void HostPoint::reach(Status failure) noexcept
    {
        std::exchange(record_, nullptr)->reach(failure);
    }
} // namespace SushiSYCL::Runtime
