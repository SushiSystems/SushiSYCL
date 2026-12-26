/**************************************************************************/
/* test_cpu_info.cpp                                                      */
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
 * @file test_cpu_info.cpp
 * @brief Tests that the machine's CPU is described without gaps.
 * @author Mustafa Garip
 * @see tests/foundation/cpu_info/README.md
 */

#include <SushiSYCL/cpu_info/cpu_info.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

namespace
{
    /// @brief Holds the memory every machine that builds this program has more of: 256 MiB.
    constexpr std::uint64_t K_LEAST_MEMORY = std::uint64_t{256} << 20;

    /// @brief Expects @p text to hold something and no blank or null character around it.
    void expect_trimmed(const std::string& text)
    {
        ASSERT_FALSE(text.empty());
        const std::string blanks(" \t\n\0", 4);
        EXPECT_EQ(blanks.find(text.front()), std::string::npos) << text;
        EXPECT_EQ(blanks.find(text.back()), std::string::npos) << text;
    }
} // namespace

TEST(Medium_CpuInfo, DescribesThisMachine)
{
    const SushiSYCL::CpuInfo cpu = SushiSYCL::read_cpu_info();
    expect_trimmed(cpu.name);
    expect_trimmed(cpu.vendor);
    EXPECT_GE(cpu.hardware_threads, 1U);
    EXPECT_GT(cpu.memory_bytes, K_LEAST_MEMORY);
    EXPECT_TRUE(cpu.architecture == "x86_64" || cpu.architecture == "aarch64") << cpu.architecture;
}

TEST(Medium_CpuInfo, TellsTheClockInMegahertzOrNot)
{
    const std::uint32_t clock = SushiSYCL::read_cpu_info().clock_mhz;
    if (clock == 0)
    {
        GTEST_SKIP() << "the system does not tell the frequency";
    }
    EXPECT_GE(clock, 100U);
    EXPECT_LE(clock, 20000U);
}

TEST(Medium_CpuInfo, HasVectorsAtLeastAsWideAsTheInstructionSetPromises)
{
    const std::uint32_t bytes = SushiSYCL::read_cpu_info().vector_bytes;
    EXPECT_TRUE(bytes == 16 || bytes == 32 || bytes == 64) << bytes;
}

TEST(Medium_CpuInfo, KnowsASensibleCacheOrNone)
{
    const SushiSYCL::CpuInfo cpu = SushiSYCL::read_cpu_info();
    if (cpu.cache_bytes == 0)
    {
        GTEST_SKIP() << "the system does not describe its caches";
    }
    // An outermost cache holds at least 32 KiB, in lines of a power of two.
    EXPECT_GE(cpu.cache_bytes, std::uint64_t{32} << 10);
    EXPECT_GE(cpu.cache_line_bytes, 16U);
    EXPECT_EQ(cpu.cache_line_bytes & (cpu.cache_line_bytes - 1), 0U);
    EXPECT_EQ(cpu.cache_bytes % cpu.cache_line_bytes, 0U);
}
