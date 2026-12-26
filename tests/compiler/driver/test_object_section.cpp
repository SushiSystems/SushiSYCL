/**************************************************************************/
/* test_object_section.cpp                                                */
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
 * @file test_object_section.cpp
 * @brief Tests that a section of an object file gets its contents and the rest stays as it is.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/object_section.hpp>

#include <gtest/gtest.h>

#include <string>

#include "minimal_objects.hpp"

using SushiSYCL::Compiler::fill_section;
using SushiSYCL::Compiler::SectionFillStatus;

/// @brief Names an object and builds it.
struct ObjectRow
{
        const char* name;         /**< The name of the row. */
        MinimalObject (*build)(); /**< Returns the object. */
};

/// @brief Runs a test on an object of each form.
class Small_ObjectSection : public testing::TestWithParam<ObjectRow>
{
};

TEST_P(Small_ObjectSection, HoldsTheContentsItWasGiven)
{
    MinimalObject object = GetParam().build();
    const std::string image(1000, 'x');

    ASSERT_EQ(fill_section(object.bytes, ".syimage", image), SectionFillStatus::Ok);

    EXPECT_EQ(object.contents(), image);
    EXPECT_EQ(object.contents_offset() % 16, 0U);
}

TEST_P(Small_ObjectSection, ChangesNothingElseInTheFile)
{
    MinimalObject object = GetParam().build();
    MinimalObject before = object;

    ASSERT_EQ(fill_section(object.bytes, ".syimage", "contents"), SectionFillStatus::Ok);

    for (const std::size_t field : {object.offset_field, object.size_field, object.symbol_size})
    {
        const std::size_t size = field == 0 ? 0 : object.field_size;
        put(before.bytes, field, size, object.number_at(field, size));
    }
    EXPECT_TRUE(object.bytes.starts_with(before.bytes));
}

TEST_P(Small_ObjectSection, IsMissedUnderAnotherName)
{
    MinimalObject object = GetParam().build();
    const std::string before = object.bytes;

    EXPECT_EQ(fill_section(object.bytes, ".syimag", "contents"), SectionFillStatus::NoSection);
    EXPECT_EQ(object.bytes, before);
}

INSTANTIATE_TEST_SUITE_P(Objects, Small_ObjectSection,
                         testing::Values(ObjectRow{"Elf", minimal_elf},
                                         ObjectRow{"Coff",
                                                   []
                                                   {
                                                       return minimal_coff(false);
                                                   }},
                                         ObjectRow{"CoffWithALongHeader",
                                                   []
                                                   {
                                                       return minimal_coff(true);
                                                   }}),
                         [](const testing::TestParamInfo<ObjectRow>& row)
                         {
                             return std::string(row.param.name);
                         });

TEST(Small_ObjectSectionFormat, RepeatsTheSizeInTheSymbolOfACoffSection)
{
    MinimalObject object = minimal_coff(false);

    ASSERT_EQ(fill_section(object.bytes, ".syimage", "contents"), SectionFillStatus::Ok);
    EXPECT_EQ(object.number_at(object.symbol_size, 4), 8U);
}

TEST(Small_ObjectSectionFormat, RefusesAFileThatIsNoObject)
{
    std::string file = "text";

    EXPECT_EQ(fill_section(file, ".syimage", "contents"), SectionFillStatus::UnknownFormat);
    EXPECT_EQ(file, "text");
}
