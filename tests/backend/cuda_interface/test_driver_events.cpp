/**************************************************************************/
/* test_driver_events.cpp                                                 */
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
 * @file test_driver_events.cpp
 * @brief Tests what an event tells of a stream.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_events.hpp>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::GpuBackend::EventHandle;
using SushiSYCL::Runtime::MarkerTiming;

TEST_F(Small_CudaInterface, EventIsUnreachedWhileTheDriverIsNotReady)
{
    EXPECT_TRUE(driver_.events->is_reached(EventHandle{}).value());

    fake_record().failures["event_query"] = SushiSYCL::CudaInterface::K_NOT_READY;
    EXPECT_FALSE(driver_.events->is_reached(EventHandle{}).value());
}

TEST_F(Small_CudaInterface, EventTellsThatTheKernelBeforeItFailed)
{
    fake_record().failures["event_query"] = 700;
    const SushiLog::LogCapture capture;

    EXPECT_EQ(driver_.events->is_reached(EventHandle{}).status(), Status::KernelFault);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST_F(Small_CudaInterface, EventTakesTheTimeOnlyWhenAsked)
{
    ASSERT_TRUE(driver_.events->create_event(MarkerTiming::Timed));
    EXPECT_EQ(fake_record().event_flags, SushiSYCL::CudaInterface::K_EVENT_TIMED);

    ASSERT_TRUE(driver_.events->create_event(MarkerTiming::Untimed));
    EXPECT_EQ(fake_record().event_flags, SushiSYCL::CudaInterface::K_EVENT_UNTIMED);
}
