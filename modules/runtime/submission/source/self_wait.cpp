/**************************************************************************/
/* self_wait.cpp                                                          */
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
 * @file self_wait.cpp
 * @brief Implements the scope of an owed point and the search for it.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include "self_wait.hpp"

#include <map>
#include <utility>

#include <SushiSYCL/submission/owed_point.hpp>

#include "mark_record.hpp"

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Points to the point the thread reaches next, or is null.
        thread_local const MarkRecord* owed_point = nullptr;
    } // namespace

    OwedPoint::OwedPoint(const Mark& mark) noexcept
        : outer_(std::exchange(owed_point, &mark.record()))
    {
    }

    OwedPoint::~OwedPoint()
    {
        owed_point = outer_;
    }

    bool wait_for_this_thread(std::vector<Mark> marks)
    {
        // A mark that was seen stays alive, so that no other point takes its address.
        std::map<const MarkRecord*, Mark> seen;
        while (owed_point != nullptr && !marks.empty())
        {
            const Mark mark = std::move(marks.back());
            marks.pop_back();
            const MarkRecord& record = mark.record();
            if (&record == owed_point)
            {
                return true;
            }
            if (!record.gate.is_open() && seen.emplace(&record, mark).second)
            {
                record.list_blockers(marks);
            }
        }
        return false;
    }
} // namespace SushiSYCL::Runtime
