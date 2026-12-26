/**************************************************************************/
/* test_integration_header.cpp                                            */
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
 * @file test_integration_header.cpp
 * @brief Tests what the header that embeds a device image holds.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/integration_header.hpp>

#include <gtest/gtest.h>

#include <string>

using SushiSYCL::Compiler::assembled_image_header;
using SushiSYCL::Compiler::embedded_image_header;
using SushiSYCL::Compiler::image_section;
using SushiSYCL::Compiler::reserved_image_header;

namespace
{
    /// @brief Expects @p text to register an image for its source as a system header.
    void expect_registration(const std::string& text)
    {
        EXPECT_TRUE(text.starts_with("#pragma clang system_header\n"));
        EXPECT_NE(text.find("SushiSYCL::ImageRegistration"), std::string::npos);
        EXPECT_NE(text.find("&SushiSYCL::K_SOURCE_ANCHOR"), std::string::npos);
    }
} // namespace

TEST(Small_IntegrationHeader, ReservesASectionThatSaysItHoldsNoImage)
{
    const std::string text = reserved_image_header();

    expect_registration(text);
    EXPECT_NE(text.find(".section .syimage,"), std::string::npos);
    EXPECT_NE(text.find("\n.balign 16\nsushisycl_device_image:\n.zero 16\n"), std::string::npos);
    EXPECT_NE(text.find("sushisycl_device_image) + 16, sushisycl_device_image[0])"),
              std::string::npos);
}

TEST(Small_IntegrationHeader, PutsTheSizeOfAnImageBeforeItInItsSection)
{
    const std::string image(0x102, 'x');
    std::string head(16, '\0');
    head[0] = 2;
    head[1] = 1;

    EXPECT_EQ(image_section(image), head + image);
}

TEST(Small_IntegrationHeader, LeavesTheBytesOfAnObjectsImageToTheAssembler)
{
    const std::string text = assembled_image_header("a.o.sushisycl/device.image", 4096);

    expect_registration(text);
    EXPECT_NE(text.find("\n.balign 16\n"), std::string::npos);
    EXPECT_NE(text.find("\n.incbin \"a.o.sushisycl/device.image\"\n"), std::string::npos);
    EXPECT_NE(text.find("sushisycl_device_image, 4096)"), std::string::npos);
    EXPECT_EQ(text.find("#embed"), std::string::npos);
}

TEST(Small_IntegrationHeader, EscapesThePathForTheAssembler)
{
    const std::string text = assembled_image_header(R"(C:\a "b"\device.image)", 1);

    EXPECT_NE(text.find(R"(.incbin "C:\\a \"b\"\\device.image")"), std::string::npos);
}

TEST(Small_IntegrationHeader, EmbedsTheImageInAnOutputThatIsAssembledLater)
{
    const std::string text = embedded_image_header("device.image");

    expect_registration(text);
    EXPECT_NE(text.find("alignas(16)"), std::string::npos);
    EXPECT_NE(text.find("\n#embed \"device.image\"\n"), std::string::npos);
    EXPECT_NE(text.find("sizeof(sushisycl_device_image)"), std::string::npos);
}
