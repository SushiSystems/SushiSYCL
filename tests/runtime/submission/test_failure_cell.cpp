/**************************************************************************/
/* test_failure_cell.cpp                                                  */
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
 * @file test_failure_cell.cpp
 * @brief Tests which failure a run keeps and which commands it touches.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/failure_cell.hpp>

#include <gtest/gtest.h>

using SushiSYCL::Status;
using SushiSYCL::Runtime::FailureCell;

TEST(Small_FailureCell, KeepsTheFirstFailure)
{
    FailureCell run;
    EXPECT_EQ(run.status(), Status::Ok);
    run.fail(Status::OutOfHostMemory, 2);
    run.fail(Status::BackendFailure, 1);
    EXPECT_EQ(run.status(), Status::OutOfHostMemory);
    EXPECT_EQ(run.status_up_to(1), Status::Ok);
}

TEST(Small_FailureCell, TouchesNoCommandBeforeTheFailedOne)
{
    FailureCell run;
    run.fail(Status::BackendFailure, 5);
    EXPECT_EQ(run.status_up_to(4), Status::Ok);
    EXPECT_EQ(run.status_up_to(5), Status::BackendFailure);
}

TEST(Small_FailureCell, TouchesEveryCommandWhenNobodyKnowsTheFailedOne)
{
    FailureCell run;
    run.fail(Status::KernelFault, 0);
    EXPECT_EQ(run.status_up_to(0), Status::KernelFault);
}
