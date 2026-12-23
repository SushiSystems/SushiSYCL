/**************************************************************************/
/* test_at_boundary.cpp                                                   */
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
 * @file test_at_boundary.cpp
 * @brief Tests what becomes of an exception at the edge of the library.
 * @author Mustafa Garip
 * @see tests/api/library_boundary/README.md
 */

#include <SushiSYCL/library_boundary/at_boundary.hpp>

#include <gtest/gtest.h>

#include <new>
#include <stdexcept>

#include <SushiLog/log/log_capture.hpp>

using SushiSYCL::Status;
using SushiSYCL::Api::at_boundary;

TEST(Small_AtBoundary, PassesOnWhatTheWorkReturns)
{
    EXPECT_EQ(at_boundary("a test",
                          []
                          {
                              return Status::NoDevice;
                          }),
              Status::NoDevice);
}

TEST(Small_AtBoundary, TurnsMissingMemoryIntoItsStatus)
{
    EXPECT_EQ(at_boundary("a test",
                          []() -> Status
                          {
                              throw std::bad_alloc();
                          }),
              Status::OutOfHostMemory);
}

TEST(Small_AtBoundary, LogsAnyOtherExceptionAndReturnsAFailure)
{
    const SushiLog::LogCapture capture;
    EXPECT_EQ(at_boundary("a test",
                          []() -> Status
                          {
                              throw std::runtime_error("a reason");
                          }),
              Status::BackendFailure);
    EXPECT_EQ(capture.count_of("a test failed: a reason; the caller gets BackendFailure"), 1U);
}
