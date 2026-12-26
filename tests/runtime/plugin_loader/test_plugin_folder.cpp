/**************************************************************************/
/* test_plugin_folder.cpp                                                 */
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
 * @file test_plugin_folder.cpp
 * @brief Tests which plugins of a folder are taken and what is said about the others.
 * @author Mustafa Garip
 * @see tests/runtime/plugin_loader/README.md
 */

#include <SushiSYCL/plugin_loader/plugin_folder.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/backend_interface/plugin_entry.hpp>
#include <SushiSYCL/dynamic_library/dynamic_library.hpp>
#include <SushiSYCL/dynamic_library/library_location.hpp>

using SushiSYCL::DynamicLibrary;
using SushiSYCL::OpenedLibrary;
using SushiSYCL::Runtime::Backend;
using SushiSYCL::Runtime::K_PLUGIN_ABI_VERSION;
using SushiSYCL::Runtime::K_PLUGIN_ENTRY_NAME;
using SushiSYCL::Runtime::PluginFolder;
using SushiSYCL::Runtime::PluginReport;

namespace
{
    /// @brief Holds what loading a folder gave and said.
    struct Outcome
    {
            std::vector<std::string> names; /**< Names the backends in order. */
            std::vector<std::string> files; /**< Names the files reported as loaded. */
            std::vector<std::string> lines; /**< Says why others were left out. */
    };

    /// @brief Keeps what it hears in an outcome that outlives it.
    class KeptReport final : public PluginReport
    {
        public:
            /// @brief Writes to @p outcome.
            explicit KeptReport(Outcome& outcome) : outcome_(outcome)
            {
            }

            void loaded(std::string_view backend, std::string_view file) override
            {
                outcome_.files.push_back(std::string(backend) + " from " + std::string(file));
            }

            void left_out(std::string_view reason) override
            {
                outcome_.lines.emplace_back(reason);
            }

        private:
            Outcome& outcome_;
    };

    /// @brief Loads the plugins of @p folder and lets their backends go again.
    Outcome load(const std::filesystem::path& folder)
    {
        Outcome outcome;
        PluginFolder plugins(folder, std::make_unique<KeptReport>(outcome));
        for (const std::unique_ptr<Backend>& backend : plugins.load())
        {
            outcome.names.emplace_back(backend->name());
        }
        return outcome;
    }

    /// @brief Loads the plugins the build put into the folder @p name.
    Outcome load_built(std::string_view name)
    {
        return load(std::filesystem::path(SY_PLUGIN_FOLDERS) / name);
    }

    /// @brief Expects one plugin to be left out with one line that holds every one of @p parts.
    void expect_left_out(const Outcome& outcome, const std::vector<std::string>& parts)
    {
        EXPECT_TRUE(outcome.names.empty());
        ASSERT_EQ(outcome.lines.size(), 1U);
        for (const std::string& part : parts)
        {
            EXPECT_NE(outcome.lines[0].find(part), std::string::npos) << outcome.lines[0];
        }
    }
} // namespace

TEST(Medium_PluginFolder, LoadsItsPluginsInTheOrderOfTheirFileNames)
{
    const Outcome outcome = load_built("usable");
    EXPECT_EQ(outcome.names, (std::vector<std::string>{"first", "second"}));
    EXPECT_TRUE(outcome.lines.empty());
    ASSERT_EQ(outcome.files.size(), 2U);
    EXPECT_TRUE(outcome.files[0].starts_with("first from ")) << outcome.files[0];
    EXPECT_NE(outcome.files[1].find("sushisycl_backend_second"), std::string::npos)
        << outcome.files[1];
}

TEST(Medium_PluginFolder, KeepsAPluginLoadedWhenItsBackendIsGone)
{
    ASSERT_EQ(load_built("usable").names.size(), 2U);
    const std::filesystem::path plugin = std::filesystem::path(SY_PLUGIN_FOLDERS) / "usable" /
                                         SushiSYCL::library_file_name("sushisycl_backend_first");
    const void* inside = nullptr;
    {
        const OpenedLibrary opened = DynamicLibrary::open(plugin);
        ASSERT_TRUE(opened.library) << opened.problem;
        inside = opened.library->symbol(K_PLUGIN_ENTRY_NAME);
    }
    EXPECT_FALSE(SushiSYCL::library_holding(inside).empty());
}

TEST(Medium_PluginFolder, NamesBothVersionsOfAnOutdatedPlugin)
{
    const std::string expected = "for " + std::to_string(K_PLUGIN_ABI_VERSION);
    expect_left_out(load_built("outdated"), {"sushisycl_backend_old", "990077", expected});
}

TEST(Medium_PluginFolder, NamesTheEntryPointALibraryLacks)
{
    expect_left_out(load_built("silent"), {"sushisycl_backend_mute", "sushisycl_backend_entry"});
}

TEST(Medium_PluginFolder, LeavesOutAPluginThatGivesNoBackend)
{
    expect_left_out(load_built("empty"), {"sushisycl_backend_hollow", "no backend"});
}

TEST(Medium_PluginFolder, LeavesOutAFileThatIsNoLibrary)
{
    const std::filesystem::path folder = std::filesystem::path(SY_PLUGIN_FOLDERS) / "damaged";
    std::filesystem::create_directories(folder);
    std::ofstream(folder / SushiSYCL::library_file_name("sushisycl_backend_text")) << "no library";
    expect_left_out(load(folder), {"sushisycl_backend_text"});
}

TEST(Medium_PluginFolder, PassesOverFilesThatAreNotNamedAsPlugins)
{
    const std::filesystem::path folder = std::filesystem::path(SY_PLUGIN_FOLDERS) / "others";
    std::filesystem::create_directories(folder);
    std::ofstream(folder / SushiSYCL::library_file_name("sushisycl")) << "no plugin";
    std::ofstream(folder / "sushisycl_backend_notes.txt") << "no plugin";
    const Outcome outcome = load(folder);
    EXPECT_TRUE(outcome.names.empty());
    EXPECT_TRUE(outcome.lines.empty());
}

TEST(Medium_PluginFolder, NamesAFolderItCannotRead)
{
    expect_left_out(load(std::filesystem::path(SY_PLUGIN_FOLDERS) / "missing"), {"missing"});
}
