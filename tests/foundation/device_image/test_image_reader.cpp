/**************************************************************************/
/* test_image_reader.cpp                                                  */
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
 * @file test_image_reader.cpp
 * @brief Tests that the reader returns what an image holds and refuses every damaged one.
 * @author Mustafa Garip
 * @see tests/foundation/device_image/README.md
 */

#include <SushiSYCL/device_image/image_reader.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <random>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/device_image/image_writer.hpp>

#include "example_image.hpp"

using namespace SushiSYCL::DeviceImage;

namespace
{
    /// @brief Seed of the random images and of the random damage.
    constexpr std::uint32_t K_SEED = 20261223;

    /// @brief Random images the round trip writes and reads.
    constexpr int K_ROUND_TRIPS = 200;

    /// @brief Damaged copies of the example the reader is given.
    constexpr int K_DAMAGED_COPIES = 5000;

    /// @brief Returns the example's bytes with @p replacement written over them at @p position.
    std::vector<std::byte> patched_example(std::size_t position, std::string_view replacement)
    {
        const auto example = ExampleImage::bytes_of(ExampleImage::K_BYTES);
        std::vector<std::byte> bytes(example.begin(), example.end());
        std::ranges::copy(ExampleImage::bytes_of(replacement),
                          std::span(bytes).subspan(position).begin());
        return bytes;
    }

    /// @brief Expects @p actual to hold the same names, kinds and bytes as @p expected.
    void expect_same_image(const Image& actual, const Image& expected)
    {
        EXPECT_EQ(actual.ids_fit_in_int, expected.ids_fit_in_int);
        ASSERT_EQ(actual.targets.size(), expected.targets.size());
        for (std::size_t target = 0; target < expected.targets.size(); ++target)
        {
            const ImageTarget& read = actual.targets[target];
            const ImageTarget& given = expected.targets[target];
            EXPECT_EQ(read.name, given.name);
            EXPECT_EQ(read.kernel_names, given.kernel_names);
            EXPECT_TRUE(std::ranges::equal(read.payloads, given.payloads,
                                           [](const Payload& left, const Payload& right)
                                           {
                                               return left.kind == right.kind &&
                                                      std::ranges::equal(left.bytes, right.bytes);
                                           }));
        }
    }

    /// @brief Makes random images and owns the names and bytes they view.
    class ImageMaker final
    {
        public:
            /// @brief Starts the sequence @p seed names.
            explicit ImageMaker(std::uint32_t seed) : random_(seed)
            {
            }

            /// @brief Returns an image of up to four targets, its names in ascending order.
            Image next()
            {
                Image image{random_() % 2 == 0, {}};
                for (const std::string_view name : names(4))
                {
                    image.targets.push_back({name, names(20), payloads(3)});
                }
                return image;
            }

        private:
            /// @brief Returns up to @p most different names of 1 to 40 bytes, any byte but zero.
            std::vector<std::string_view> names(std::size_t most)
            {
                std::set<std::string> different;
                const std::size_t count = random_() % (most + 1);
                while (different.size() < count)
                {
                    std::string name(1 + random_() % 40, '\0');
                    std::ranges::generate(name,
                                          [this]
                                          {
                                              return static_cast<char>(1 + random_() % 255);
                                          });
                    different.insert(std::move(name));
                }
                std::vector<std::string_view> views;
                for (const std::string& name : different)
                {
                    views.push_back(texts_.emplace_back(name));
                }
                return views;
            }

            /// @brief Returns up to @p most payloads of 0 to 70 random bytes.
            std::vector<Payload> payloads(std::size_t most)
            {
                std::vector<Payload> payloads(random_() % (most + 1));
                for (Payload& payload : payloads)
                {
                    std::string& text = texts_.emplace_back(random_() % 71, '\0');
                    std::ranges::generate(text,
                                          [this]
                                          {
                                              return static_cast<char>(random_());
                                          });
                    payload = {{'K', 'I', 'N', static_cast<char>('A' + random_() % 26)},
                               ExampleImage::bytes_of(text)};
                }
                return payloads;
            }

            /// @brief The sequence every size and byte comes from.
            std::mt19937 random_;

            /// @brief The characters the images view; a deque never moves them.
            std::deque<std::string> texts_;
    };

    /// @brief Expects @p count random images to come back from the writer's bytes unchanged.
    void expect_round_trips(int count)
    {
        ImageMaker maker(K_SEED);
        for (int round = 0; round < count; ++round)
        {
            SCOPED_TRACE(round);
            const Image image = maker.next();
            const std::vector<std::byte> bytes = write_image(image).bytes;
            const ImageReadResult result = read_image(bytes);
            ASSERT_EQ(result.status, ImageReadStatus::Ok);
            expect_same_image(result.image, image);
        }
    }

    /// @brief Expects the reader to refuse every image that ends before the example does.
    void expect_every_truncation_refused()
    {
        const auto example = ExampleImage::bytes_of(ExampleImage::K_BYTES);
        for (std::size_t size = 0; size < example.size(); ++size)
        {
            const auto cut = example.first(size);
            const std::vector<std::byte> bytes(cut.begin(), cut.end());
            EXPECT_NE(read_image(bytes).status, ImageReadStatus::Ok) << "cut to " << size;
        }
    }

    /// @brief Returns whether @p part lies inside @p whole.
    bool lies_inside(std::span<const std::byte> part, std::span<const std::byte> whole)
    {
        const std::less_equal<const std::byte*> not_after;
        return not_after(whole.data(), part.data()) &&
               not_after(part.data() + part.size(), whole.data() + whole.size());
    }

    /// @brief Expects every name and payload of @p image to lie inside @p bytes.
    void expect_views_inside(const Image& image, std::span<const std::byte> bytes)
    {
        for (const ImageTarget& target : image.targets)
        {
            EXPECT_TRUE(lies_inside(ExampleImage::bytes_of(target.name), bytes));
            for (const std::string_view kernel : target.kernel_names)
            {
                EXPECT_TRUE(lies_inside(ExampleImage::bytes_of(kernel), bytes));
            }
            for (const Payload& payload : target.payloads)
            {
                EXPECT_TRUE(lies_inside(payload.bytes, bytes));
            }
        }
    }

    /// @brief Reads @p count damaged examples, checks the views and returns how many were read.
    int expect_damage_stays_inside(int count)
    {
        std::mt19937 random(K_SEED);
        int read = 0;
        for (int copy = 0; copy < count; ++copy)
        {
            std::vector<std::byte> bytes = patched_example(0, "");
            const std::size_t changes = 1 + random() % 4;
            for (std::size_t change = 0; change < changes; ++change)
            {
                bytes[random() % bytes.size()] = static_cast<std::byte>(random());
            }
            const ImageReadResult result = read_image(bytes);
            expect_views_inside(result.image, bytes);
            read += result.status == ImageReadStatus::Ok ? 1 : 0;
        }
        return read;
    }
} // namespace

TEST(Small_ImageReader, ReadsTheExampleOfTheReadme)
{
    const ImageReadResult result = read_image(ExampleImage::bytes_of(ExampleImage::K_BYTES));

    ASSERT_EQ(result.status, ImageReadStatus::Ok);
    EXPECT_EQ(result.format_version, 1U);
    expect_same_image(result.image, ExampleImage::values());
}

TEST(Small_ImageReader, ReturnsWhatTheWriterWasGiven)
{
    expect_round_trips(K_ROUND_TRIPS);
}

TEST(Small_ImageReader, RefusesANewerVersionAndNamesIt)
{
    const std::vector<std::byte> newer = patched_example(4, "\x02");

    const ImageReadResult result = read_image(newer);

    EXPECT_EQ(result.status, ImageReadStatus::UnsupportedVersion);
    EXPECT_EQ(result.format_version, 2U);
}

TEST(Small_ImageReader, RefusesBytesThatDoNotOpenWithTheMagic)
{
    EXPECT_EQ(read_image(patched_example(3, "N")).status, ImageReadStatus::NotAnImage);
}

TEST(Small_ImageReader, RefusesEveryTruncation)
{
    expect_every_truncation_refused();
}

TEST(Small_ImageReader, ReturnsNoViewOutsideADamagedImage)
{
    const int read = expect_damage_stays_inside(K_DAMAGED_COPIES);

    EXPECT_GT(read, 0) << "no damaged image was read, so no view was checked";
}

/// @brief Holds one change to the example that breaks a rule of the format.
struct Damage
{
        std::string_view label;       /**< Names the row in the test's name. */
        std::size_t position;         /**< Where the change goes. */
        std::string_view replacement; /**< The bytes written there. */
};

/// @brief Runs one broken rule per row.
class Small_ImageReaderRefusal : public testing::TestWithParam<Damage>
{
};

TEST_P(Small_ImageReaderRefusal, CallsTheImageMalformed)
{
    const std::vector<std::byte> bytes =
        patched_example(GetParam().position, GetParam().replacement);

    EXPECT_EQ(read_image(bytes).status, ImageReadStatus::Malformed);
}

INSTANTIATE_TEST_SUITE_P(Small_Rules, Small_ImageReaderRefusal,
                         testing::Values(Damage{"UnknownFlag", 8, "\x03"},
                                         Damage{"MoreTargetsThanFit", 12, "\xFF\xFF\xFF\xFF"},
                                         Damage{"TargetNameOutside", 16, "\x60"},
                                         Damage{"EmptyTargetName", 20, std::string_view("\0", 1)},
                                         Damage{"MoreKernelsThanFit", 24, "\xFF\xFF\xFF\xFF"},
                                         Damage{"MorePayloadsThanFit", 28, "\xFF\xFF\xFF\xFF"},
                                         Damage{"KernelNameOutside", 36, "\xFF"},
                                         Damage{"EmptyKernelName", 36, std::string_view("\0", 1)},
                                         Damage{"PayloadOffItsAlignment", 44, "\x51"},
                                         Damage{"PayloadOutside", 48, "\xFF"},
                                         Damage{"NoZeroByteAfterAPayload", 83, "d"}),
                         [](const testing::TestParamInfo<Damage>& row)
                         {
                             return std::string(row.param.label);
                         });

/// @brief Holds a character that breaks the order of two kernel names.
struct NameOrder
{
        std::string_view label;        /**< Names the row in the test's name. */
        std::string_view first_kernel; /**< The name written over the first of the two. */
};

/// @brief Runs one broken order per row.
class Small_ImageReaderNameOrder : public testing::TestWithParam<NameOrder>
{
};

TEST_P(Small_ImageReaderNameOrder, CallsTheImageMalformed)
{
    // The header and three records take 48 bytes and the target's name 1, so "a" is at 49.
    std::vector<std::byte> bytes = write_image({false, {{"t", {"a", "b"}, {}}}}).bytes;
    ASSERT_EQ(bytes[49], std::byte{'a'});
    bytes[49] = static_cast<std::byte>(GetParam().first_kernel.front());

    EXPECT_EQ(read_image(bytes).status, ImageReadStatus::Malformed);
}

INSTANTIATE_TEST_SUITE_P(Small_Orders, Small_ImageReaderNameOrder,
                         testing::Values(NameOrder{"SameName", "b"}, NameOrder{"Descending", "c"}),
                         [](const testing::TestParamInfo<NameOrder>& row)
                         {
                             return std::string(row.param.label);
                         });
