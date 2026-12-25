/**************************************************************************/
/* main.cpp                                                               */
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
 * @file main.cpp
 * @brief Times the compiles of build trees and prints their processor time.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <SushiSYCL/driver/system_file_store.hpp>
#include <SushiSYCL/driver/system_process_runner.hpp>

#include "compile_case.hpp"
#include "compile_database.hpp"
#include "compile_timing.hpp"
#include "processor_clock.hpp"
#include "run_options.hpp"

namespace
{
    using namespace CompileTimeBenchmark;

    /// @brief Names the file CMake exports the compile lines of a tree to.
    constexpr const char* K_DATABASE = "/compile_commands.json";

    /// @brief Is what starts the compiles of this tree's kernels, as CMake launches them.
    constexpr const char* K_OWN_LAUNCHER =
        "\"" SY_BENCHMARK_DRIVER "\" --front-end \"" SY_BENCHMARK_FRONT_END "\" --launch";

    /// @brief Returns what is measured without options: this tree's own unit of kernels.
    RunOptions default_options()
    {
        RunOptions options;
        options.trees = {{"sushisycl", SY_BENCHMARK_TREE, K_OWN_LAUNCHER}};
        options.sources = {"applications/benchmarks/launch/kernel_paths.cpp"};
        return options;
    }

    /// @brief Finds each source in each tree, or prints why one has none.
    std::optional<std::vector<CompileCase>> find_cases(const RunOptions& options,
                                                       const std::string& object)
    {
        const SushiSYCL::Compiler::SystemFileStore files;
        std::vector<CompileDatabase> databases;
        for (const Tree& tree : options.trees)
        {
            const std::optional<std::string> text = files.read(tree.folder + K_DATABASE);
            databases.push_back(text ? read_compile_database(*text)
                                     : CompileDatabase{{}, "the file cannot be read"});
            if (!databases.back().problem.empty())
            {
                std::cerr << "compile_time: " << tree.folder << K_DATABASE << ": "
                          << databases.back().problem << '\n';
                return std::nullopt;
            }
        }
        std::vector<CompileCase> cases;
        for (const std::string& source : options.sources)
        {
            for (std::size_t place = 0; place < options.trees.size(); ++place)
            {
                FoundCase found =
                    find_case(options.trees[place], databases[place].entries, source, object);
                if (!found.problem.empty())
                {
                    std::cerr << "compile_time: " << found.problem << '\n';
                    return std::nullopt;
                }
                cases.push_back(std::move(found.compile));
            }
        }
        return cases;
    }

    /// @brief Times what @p options name, with the objects in @p folder.
    int measure(const RunOptions& options, const std::filesystem::path& folder)
    {
        const std::optional<std::vector<CompileCase>> cases =
            find_cases(options, (folder / "measured.o").generic_string());
        if (!cases)
        {
            return 2;
        }
        const OpenedClock opened = open_processor_clock();
        if (opened.clock == nullptr)
        {
            std::cerr << "compile_time: " << opened.problem << '\n';
            return 1;
        }
        std::ofstream file;
        if (!options.results.empty())
        {
            file.open(options.results, std::ios::binary);
            if (!file)
            {
                std::cerr << "compile_time: " << options.results << " cannot be written\n";
                return 1;
            }
        }
        std::ostream& out = options.results.empty() ? std::cout : file;
        SushiSYCL::Compiler::SystemProcessRunner runner;
        const bool is_timed = time_compiles(*cases, options.samples, runner, *opened.clock, out);
        return is_timed && out.flush() ? 0 : 1;
    }
} // namespace

int main(int count, char** arguments)
{
    const ParsedOptions parsed =
        parse_options({arguments + (count > 0 ? 1 : 0), arguments + count}, default_options());
    if (!parsed.error.empty())
    {
        std::cerr << "compile_time: " << parsed.error << '\n';
        return 2;
    }
    std::error_code failure;
    const std::filesystem::path start = std::filesystem::current_path(failure);
    const std::filesystem::path folder =
        std::filesystem::temp_directory_path(failure) / "sushisycl_compile_time";
    std::filesystem::create_directories(folder, failure);
    if (failure)
    {
        std::cerr << "compile_time: " << folder.generic_string() << ": " << failure.message()
                  << '\n';
        return 1;
    }
    const int code = measure(parsed.options, folder);
    std::filesystem::current_path(start, failure);
    std::filesystem::remove_all(folder, failure);
    return code;
}
