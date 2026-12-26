/**************************************************************************/
/* target_table.hpp                                                       */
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
 * @file target_table.hpp
 * @brief Declares the targets a line can name, one by one or by a word.
 * @author Mustafa Garip
 * @see modules/compiler/driver/README.md
 */

#pragma once

#include <string>
#include <vector>

#include <SushiSYCL/driver/device_pipeline.hpp>

namespace SushiSYCL::Compiler
{
    class DeviceTarget;
    class MachineDevices;

    /// @brief Holds the targets a list of names stands for, or why the list was refused.
    struct ResolvedTargets
    {
            std::vector<LineTarget> targets; /**< Holds each target once, in the list's order. */
            std::string note;    /**< One line about what `this-machine` lacks; may be empty. */
            std::string problem; /**< One line for the user; empty when every name has a target. */
    };

    /**
     * @brief Finds the target of each name.
     *
     * The word `this-machine` stands for the devices of this machine and `any-machine` for the
     * targets whose code runs on every GPU SushiSYCL supports.
     */
    class TargetTable final
    {
        public:
            /// @brief Takes the targets in the order messages name them; all outlive the table, as
            /// @p devices does.
            TargetTable(std::vector<const DeviceTarget*> targets, MachineDevices& devices);

            /// @brief Returns the targets @p names stand for; only `this-machine` asks for devices.
            [[nodiscard]] ResolvedTargets resolve(const std::vector<std::string>& names) const;

            /// @brief Returns everything a list can name, for messages.
            [[nodiscard]] std::string spellings() const;

        private:
            /// @brief Adds the target that claims @p name, or the problem that none does.
            void add_named(const std::string& name, ResolvedTargets& resolved) const;

            /// @brief Adds the portable targets of every kind.
            void add_portable(ResolvedTargets& resolved) const;

            /// @brief Adds the targets of the devices of this machine whose tools are there.
            void add_this_machine(ResolvedTargets& resolved) const;

            std::vector<const DeviceTarget*> targets_; /**< The targets a list can name. */
            MachineDevices& devices_;                  /**< Finds the devices of this machine. */
    };
} // namespace SushiSYCL::Compiler
