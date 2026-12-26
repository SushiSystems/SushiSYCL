/**************************************************************************/
/* target_table.cpp                                                       */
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
 * @file target_table.cpp
 * @brief Implements the search for the targets of a list.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#include <SushiSYCL/driver/target_table.hpp>

#include <algorithm>
#include <string_view>
#include <utility>

#include <SushiSYCL/driver/device_compiler.hpp>
#include <SushiSYCL/driver/device_target.hpp>
#include <SushiSYCL/driver/machine_devices.hpp>

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::string_view K_THIS_MACHINE = "this-machine";
        constexpr std::string_view K_ANY_MACHINE = "any-machine";

        /// @brief Adds @p target under @p name unless @p resolved has that name.
        void add_once(const std::string& name, const DeviceTarget* target,
                      ResolvedTargets& resolved)
        {
            if (!std::ranges::contains(resolved.targets, name, &LineTarget::name))
            {
                resolved.targets.push_back({name, target});
            }
        }

        /// @brief Adds @p sentence to the line @p note.
        void add_sentence(std::string_view sentence, std::string& note)
        {
            note += note.empty() ? "" : "; ";
            note += sentence;
        }
    } // namespace

    TargetTable::TargetTable(std::vector<const DeviceTarget*> targets, MachineDevices& devices)
        : targets_(std::move(targets)), devices_(devices)
    {
    }

    ResolvedTargets TargetTable::resolve(const std::vector<std::string>& names) const
    {
        ResolvedTargets resolved;
        for (const std::string& name : names)
        {
            if (name == K_THIS_MACHINE)
            {
                add_this_machine(resolved);
            }
            else if (name == K_ANY_MACHINE)
            {
                add_portable(resolved);
            }
            else
            {
                add_named(name, resolved);
            }
        }
        return resolved;
    }

    std::string TargetTable::spellings() const
    {
        std::string list;
        for (const DeviceTarget* const target : targets_)
        {
            list += target->spelling();
            list += ", ";
        }
        return list + std::string(K_THIS_MACHINE) + ", " + std::string(K_ANY_MACHINE);
    }

    void TargetTable::add_named(const std::string& name, ResolvedTargets& resolved) const
    {
        const auto target = std::ranges::find_if(targets_,
                                                 [&name](const DeviceTarget* candidate)
                                                 {
                                                     return candidate->claims(name);
                                                 });
        if (target != targets_.end())
        {
            add_once(name, *target, resolved);
        }
        else if (resolved.problem.empty())
        {
            resolved.problem = "unknown target '" + name + "'; the targets are: " + spellings();
        }
    }

    void TargetTable::add_portable(ResolvedTargets& resolved) const
    {
        for (const DeviceTarget* const target : targets_)
        {
            for (const std::string& name : target->portable_names())
            {
                add_once(name, target, resolved);
            }
        }
    }

    void TargetTable::add_this_machine(ResolvedTargets& resolved) const
    {
        const std::vector<MachineDevice> devices = devices_.list();
        bool has_gpu = false;
        for (const DeviceTarget* const target : targets_)
        {
            const DeviceCompiler* const compiler = target->device_compiler();
            for (const std::string& name : target->names_on(devices))
            {
                has_gpu = has_gpu || compiler != nullptr;
                const std::string problem =
                    compiler == nullptr ? "" : compiler->pass_options(name, false).problem;
                if (problem.empty())
                {
                    add_once(name, target, resolved);
                }
                else
                {
                    add_sentence("left out a GPU of this machine: " + problem, resolved.note);
                }
            }
        }
        if (!has_gpu)
        {
            add_sentence("this machine has no GPU that SushiSYCL can use", resolved.note);
        }
    }
} // namespace SushiSYCL::Compiler
