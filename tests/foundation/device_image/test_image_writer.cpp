/**************************************************************************/
/* test_image_writer.cpp                                                  */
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
 * @file test_image_writer.cpp
 * @brief Tests that the writer lays an image out as the README says and refuses what cannot be read.
 * @author Mustafa Garip
 * @see tests/foundation/device_image/README.md
 */

#include <SushiSYCL/device_image/image_writer.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "example_image.hpp"

using namespace SushiSYCL::DeviceImage;

TEST(Small_ImageWriter, WritesTheExampleOfTheReadme)
{
    const ImageWriteResult result = write_image(ExampleImage::values());

    EXPECT_EQ(result.status, ImageWriteStatus::Ok);
    EXPECT_TRUE(std::ranges::equal(result.bytes, ExampleImage::bytes_of(ExampleImage::K_BYTES)));
}

TEST(Small_ImageWriter, EndsAPayloadThatFillsItsAlignmentWithAZeroByte)
{
    // The header and two records take 44 bytes and the name 4, so the payload fills 48 to 63.
    const Image image{false, {{"host", {}, {{{}, ExampleImage::bytes_of("0123456789abcdef")}}}}};

    const std::vector<std::byte> bytes = write_image(image).bytes;

    ASSERT_EQ(bytes.size(), 80U);
    EXPECT_EQ(bytes[63], std::byte{'f'});
    EXPECT_EQ(bytes[64], std::byte{0});
}

TEST(Small_ImageWriter, WritesTheSameBytesForEveryOrderOfTargetsAndKernels)
{
    const Image image{false, {{"a", {"f", "g"}, {}}, {"b", {}, {}}}};
    const Image reordered{false, {{"b", {}, {}}, {"a", {"g", "f"}, {}}}};

    EXPECT_EQ(write_image(reordered).bytes, write_image(image).bytes);
}

/// @brief Holds an image the writer refuses and the status it gives.
struct RefusedImage
{
        std::string_view label;  /**< Names the row in the test's name. */
        Image image;             /**< The image to write. */
        ImageWriteStatus status; /**< The expected status. */
};

/// @brief Runs one refusal per row.
class Small_ImageWriterRefusal : public testing::TestWithParam<RefusedImage>
{
};

TEST_P(Small_ImageWriterRefusal, GivesTheStatusAndNoBytes)
{
    const ImageWriteResult result = write_image(GetParam().image);

    EXPECT_EQ(result.status, GetParam().status);
    EXPECT_TRUE(result.bytes.empty());
}

INSTANTIATE_TEST_SUITE_P(
    Small_Names, Small_ImageWriterRefusal,
    testing::Values(
        RefusedImage{"EmptyTargetName", {false, {{"", {}, {}}}}, ImageWriteStatus::EmptyName},
        RefusedImage{
            "EmptyKernelName", {false, {{"a", {"f", ""}, {}}}}, ImageWriteStatus::EmptyName},
        RefusedImage{"DuplicateTarget",
                     {false, {{"a", {}, {}}, {"b", {}, {}}, {"a", {}, {}}}},
                     ImageWriteStatus::DuplicateName},
        RefusedImage{"DuplicateKernel",
                     {false, {{"a", {"f", "g", "f"}, {}}}},
                     ImageWriteStatus::DuplicateName}),
    [](const testing::TestParamInfo<RefusedImage>& row)
    {
        return std::string(row.param.label);
    });

TEST(Small_ImageWriter, RefusesAnImageThatThirtyTwoBitOffsetsCannotReach)
{
    const std::vector<std::byte> mebibyte(1U << 20U);
    const Image image{false, {{"a", {}, std::vector<Payload>(4096, Payload{{}, mebibyte})}}};

    const ImageWriteResult result = write_image(image);

    EXPECT_EQ(result.status, ImageWriteStatus::TooLarge);
    EXPECT_TRUE(result.bytes.empty());
}
