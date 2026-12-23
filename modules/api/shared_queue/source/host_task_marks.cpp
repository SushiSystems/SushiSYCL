/**************************************************************************/
/* host_task_marks.cpp                                                    */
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
 * @file host_task_marks.cpp
 * @brief Implements the marks of the host tasks that run beside the lanes of a queue.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/host_task_marks.hpp>

#include <algorithm>
#include <iterator>

namespace SushiSYCL::Api
{
    void HostTaskMarks::add(std::uint64_t submission, const Runtime::Mark& mark)
    {
        // A failed task stays, so that a command behind it learns of the failure.
        std::erase_if(entries_,
                      [](const Entry& entry)
                      {
                          return entry.mark.is_issued() && entry.mark.status() == Status::Ok;
                      });
        entries_.push_back({submission, mark});
    }

    std::optional<Runtime::Mark> HostTaskMarks::find(std::uint64_t submission) const
    {
        const auto found = std::ranges::lower_bound(entries_, submission, {}, &Entry::submission);
        if (found == entries_.end() || found->submission != submission)
        {
            return std::nullopt;
        }
        return found->mark;
    }

    void HostTaskMarks::list(std::vector<Runtime::Mark>& marks) const
    {
        std::ranges::transform(entries_, std::back_inserter(marks), &Entry::mark);
    }

    void HostTaskMarks::take_ended(std::vector<Status>& failures)
    {
        std::erase_if(entries_,
                      [&failures](const Entry& entry)
                      {
                          const bool has_ended = entry.mark.is_issued();
                          if (has_ended && entry.mark.status() != Status::Ok)
                          {
                              failures.push_back(entry.mark.status());
                          }
                          return has_ended;
                      });
    }
} // namespace SushiSYCL::Api
