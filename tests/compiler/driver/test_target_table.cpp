/**************************************************************************/
/* test_target_table.cpp                                                  */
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
 * @file test_target_table.cpp
 * @brief Tests which targets a list of names and words stands for.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/target_table.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/driver/device_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>

#include "../listed_devices.hpp"

using namespace SushiSYCL::Compiler;

using Names = std::vector<std::string>;

namespace
{
    /// @brief A CPU: one name on every machine and no compiler.
    class CpuTarget : public DeviceTarget
    {
        public:
            std::string_view spelling() const noexcept override
            {
                return "cpu";
            }

            bool claims(std::string_view name) const noexcept override
            {
                return name == "cpu";
            }

            std::vector<std::string> portable_names() const override
            {
                return {"cpu"};
            }

            std::vector<std::string> names_on(const std::vector<MachineDevice>&) const override
            {
                return {"cpu"};
            }

            std::vector<std::string> host_pass_macros() const override
            {
                return {};
            }

            const DeviceCompiler* device_compiler() const noexcept override
            {
                return nullptr;
            }
    };

    /// @brief A kind of GPU: `gpu<N>` for one and `gpu-any` for all, compiled by itself.
    class GpuTarget final : public DeviceTarget, public DeviceCompiler
    {
        public:
            std::string_view spelling() const noexcept override
            {
                return "gpu<N>";
            }

            bool claims(std::string_view name) const noexcept override
            {
                return name.starts_with("gpu");
            }

            std::vector<std::string> portable_names() const override
            {
                return {"gpu-any"};
            }

            std::vector<std::string>
            names_on(const std::vector<MachineDevice>& devices) const override
            {
                std::vector<std::string> names;
                for (const MachineDevice& device : devices)
                {
                    names.push_back("gpu" + std::to_string(device.architecture));
                }
                return names;
            }

            std::vector<std::string> host_pass_macros() const override
            {
                return {};
            }

            const DeviceCompiler* device_compiler() const noexcept override
            {
                return this;
            }

            PassOptions pass_options(std::string_view name, bool) const override
            {
                return {{}, "", "", name == lacks_tools_for ? "no tools" : ""};
            }

            DeviceCode finish(const DeviceBuild&, ProcessRunner&, FileStore&) const override
            {
                return {};
            }

            std::string lacks_tools_for; /**< The name its compiler refuses. */
    };
} // namespace

/// @brief Resolves lists over a CPU and one kind of GPU, on a machine with three GPUs.
class Small_TargetTable : public testing::Test
{
    protected:
        /// @brief Returns the names of the targets @p names stand for.
        Names names_of(const Names& names)
        {
            resolved_ = table_.resolve(names);
            Names found;
            std::ranges::transform(resolved_.targets, std::back_inserter(found), &LineTarget::name);
            return found;
        }

        ListedDevices devices_{{{"one", 7}, {"one", 7}, {"one", 9}}}; /**< The machine. */
        CpuTarget cpu_;                                               /**< The first target. */
        GpuTarget gpu_;                                               /**< The second target. */
        TargetTable table_{{&cpu_, &gpu_}, devices_};                 /**< The table. */
        ResolvedTargets resolved_; /**< The result of the last list. */
};

TEST_F(Small_TargetTable, KeepsNamesInTheirOrderAndAsksForNoDevice)
{
    EXPECT_EQ(names_of({"gpu3", "cpu", "gpu3"}), (Names{"gpu3", "cpu"}));
    EXPECT_EQ(resolved_.targets[0].target, &gpu_);
    EXPECT_EQ(resolved_.targets[1].target, &cpu_);
    EXPECT_EQ(devices_.times_asked, 0);
}

TEST_F(Small_TargetTable, NamesEachDeviceOfThisMachineOnce)
{
    EXPECT_EQ(names_of({"this-machine"}), (Names{"cpu", "gpu7", "gpu9"}));
    EXPECT_EQ(resolved_.note, "");
}

TEST_F(Small_TargetTable, TakesThePortableNamesForAnyMachineWithoutLookingAtThisOne)
{
    EXPECT_EQ(names_of({"any-machine", "gpu9", "cpu"}), (Names{"cpu", "gpu-any", "gpu9"}));
    EXPECT_EQ(devices_.times_asked, 0);
}

TEST_F(Small_TargetTable, LeavesOutADeviceOfThisMachineWhoseToolsAreMissingAndSaysWhy)
{
    gpu_.lacks_tools_for = "gpu7";

    EXPECT_EQ(names_of({"this-machine"}), (Names{"cpu", "gpu9"}));
    EXPECT_NE(resolved_.note.find("no tools"), std::string::npos) << resolved_.note;
    EXPECT_EQ(resolved_.problem, "");
}

TEST_F(Small_TargetTable, KeepsADeviceThatIsNamedWithoutItsTools)
{
    gpu_.lacks_tools_for = "gpu7";

    EXPECT_EQ(names_of({"gpu7"}), (Names{"gpu7"}));
    EXPECT_EQ(resolved_.note, "");
}

TEST_F(Small_TargetTable, SaysThatAMachineHasNoGpu)
{
    ListedDevices none;
    const ResolvedTargets resolved = TargetTable({&cpu_, &gpu_}, none).resolve({"this-machine"});

    ASSERT_EQ(resolved.targets.size(), 1U);
    EXPECT_EQ(resolved.targets[0].name, "cpu");
    EXPECT_NE(resolved.note.find("no GPU"), std::string::npos) << resolved.note;
}

TEST_F(Small_TargetTable, ListsWhatALineCanNameForAnUnknownName)
{
    static_cast<void>(names_of({"cpu", "moon", "sun"}));

    EXPECT_EQ(resolved_.problem,
              "unknown target 'moon'; the targets are: cpu, gpu<N>, this-machine, any-machine");
}
