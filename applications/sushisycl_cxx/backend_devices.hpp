/**************************************************************************/
/* backend_devices.hpp                                                    */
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
 * @file backend_devices.hpp
 * @brief Declares the devices of the machine as the backends of the runtime find them.
 * @author Mustafa Garip
 * @see applications/sushisycl_cxx/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/driver/machine_devices.hpp>
#include <SushiSYCL/plugin_loader/backend_source.hpp>

namespace SushiSYCL::Compiler
{
    /// @brief Lists what the backends of a source find, which is what a program can run on.
    class BackendDevices final : public MachineDevices
    {
        public:
            /// @brief Takes the backends from @p source, which outlives the list.
            explicit BackendDevices(Runtime::BackendSource& source);

            /// @brief Loads the backends, asks each one for its devices and unloads them again.
            [[nodiscard]] std::vector<MachineDevice> list() override;

        private:
            Runtime::BackendSource& source_;
    };
} // namespace SushiSYCL::Compiler
