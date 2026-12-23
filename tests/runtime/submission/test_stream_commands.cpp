/**************************************************************************/
/* test_stream_commands.cpp                                               */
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
 * @file test_stream_commands.cpp
 * @brief Tests that each command reaches the stream with its own values.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/stream_commands.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/recording_backend/recording_stream.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::Recording;
using SushiSYCL::RecordingBackend::RecordingStream;

TEST(Small_StreamCommands, GiveTheStreamWhatTheyHold)
{
    Recording recording;
    RecordingStream stream(recording);
    KernelLaunch launch;
    launch.global_range = {1, 1, 7};
    StridedCopy copy;
    copy.row_count = 3;
    EXPECT_EQ(LaunchCommand{launch}.run(stream), Status::Ok);
    EXPECT_EQ((CopyCommand{nullptr, nullptr, 16}.run(stream)), Status::Ok);
    EXPECT_EQ(StridedCopyCommand{copy}.run(stream), Status::Ok);
    EXPECT_EQ((SetCommand{nullptr, SetPattern{}, 5}.run(stream)), Status::Ok);
    EXPECT_EQ(recording.calls,
              (std::vector<std::string>{"launch 7", "copy 16", "copy rows 3", "set 5"}));
}
