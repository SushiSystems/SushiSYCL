/**************************************************************************/
/* test_host_task_marks.cpp                                               */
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
 * @file test_host_task_marks.cpp
 * @brief Tests the marks of the host tasks beside the lanes.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/host_task_marks.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/mark.hpp>

using SushiSYCL::Status;
using SushiSYCL::Api::HostTaskMarks;
using SushiSYCL::Runtime::HostPoint;
using SushiSYCL::Runtime::Mark;

namespace
{
    /// @brief Returns how many marks @p marks lists.
    std::size_t listed(const HostTaskMarks& marks)
    {
        std::vector<Mark> list;
        marks.list(list);
        return list.size();
    }
} // namespace

TEST(Small_HostTaskMarks, FindATaskByItsSubmission)
{
    HostTaskMarks marks;
    const HostPoint first = HostPoint::create({}).value();
    HostPoint second = HostPoint::create({}).value();
    marks.add(3, first.mark());
    marks.add(7, second.mark());
    second.reach(Status::Ok);
    EXPECT_FALSE(marks.find(3)->is_issued());
    EXPECT_TRUE(marks.find(7)->is_issued());
    EXPECT_FALSE(marks.find(5));
    EXPECT_FALSE(marks.find(8));
}

TEST(Small_HostTaskMarks, ForgetTasksThatHaveEndedWellWhenOneIsAdded)
{
    HostTaskMarks marks;
    HostPoint well = HostPoint::create({}).value();
    HostPoint badly = HostPoint::create({}).value();
    const HostPoint open = HostPoint::create({}).value();
    marks.add(1, well.mark());
    marks.add(2, badly.mark());
    well.reach(Status::Ok);
    badly.reach(Status::HostTaskFailed);
    marks.add(3, open.mark());
    EXPECT_FALSE(marks.find(1));
    EXPECT_EQ(marks.find(2)->status(), Status::HostTaskFailed);
    EXPECT_EQ(listed(marks), 2U);
}

TEST(Small_HostTaskMarks, HandTheFailuresOfEndedTasksOverOnce)
{
    HostTaskMarks marks;
    HostPoint well = HostPoint::create({}).value();
    HostPoint badly = HostPoint::create({}).value();
    const HostPoint open = HostPoint::create({}).value();
    marks.add(1, well.mark());
    marks.add(2, badly.mark());
    marks.add(3, open.mark());
    well.reach(Status::Ok);
    badly.reach(Status::HostTaskFailed);
    std::vector<Status> failures;
    marks.take_ended(failures);
    marks.take_ended(failures);
    EXPECT_EQ(failures, std::vector<Status>{Status::HostTaskFailed});
    EXPECT_EQ(listed(marks), 1U);
}
