/**************************************************************************/
/* listed_devices.hpp                                                     */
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
 * @file listed_devices.hpp
 * @brief Defines a machine with the devices a test gives it.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#pragma once

#include <utility>
#include <vector>

#include <SushiSYCL/driver/machine_devices.hpp>

/// @brief Answers with a list and counts how often it was asked.
class ListedDevices final : public SushiSYCL::Compiler::MachineDevices
{
    public:
        /// @brief Has @p devices.
        explicit ListedDevices(std::vector<SushiSYCL::Compiler::MachineDevice> devices = {})
            : devices_(std::move(devices))
        {
        }

        std::vector<SushiSYCL::Compiler::MachineDevice> list() override
        {
            ++times_asked;
            return devices_;
        }

        int times_asked = 0; /**< Counts the calls of `list`. */

    private:
        std::vector<SushiSYCL::Compiler::MachineDevice> devices_;
};
