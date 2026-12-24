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

using SushiSYCL::Compiler::integration_header;

TEST(Small_IntegrationHeader, EmbedsTheImageAndRegistersItForItsSource)
{
    const std::string text = integration_header("device.image");

    EXPECT_TRUE(text.starts_with("#pragma clang system_header\n"));
    EXPECT_NE(text.find("alignas(16)"), std::string::npos);
    EXPECT_NE(text.find("\n#embed \"device.image\"\n"), std::string::npos);
    EXPECT_NE(text.find("SushiSYCL::ImageRegistration"), std::string::npos);
    EXPECT_NE(text.find("&SushiSYCL::K_SOURCE_ANCHOR"), std::string::npos);
}
