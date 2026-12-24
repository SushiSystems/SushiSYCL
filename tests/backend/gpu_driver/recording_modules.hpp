/**************************************************************************/
/* recording_modules.hpp                                                  */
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
 * @file recording_modules.hpp
 * @brief Declares modules whose code is text.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/gpu_driver/module_calls.hpp>

#include "driver_record.hpp"

/// @brief Takes the bytes of every payload as code and writes down which it loads.
class RecordingModules final : public SushiSYCL::GpuBackend::ModuleCalls
{
        using Status = SushiSYCL::Status;
        using CodeBytes = SushiSYCL::GpuBackend::CodeBytes;
        using ModuleHandle = SushiSYCL::GpuBackend::ModuleHandle;
        using FunctionHandle = SushiSYCL::GpuBackend::FunctionHandle;

    public:
        /// @brief Writes to @p record, which outlives the object.
        explicit RecordingModules(DriverRecord& record) : record_(record)
        {
        }

        std::vector<CodeBytes>
        usable_code(const SushiSYCL::DeviceImage::Image& image) const override
        {
            std::vector<CodeBytes> codes;
            for (const auto& target : image.targets)
            {
                for (const auto& payload : target.payloads)
                {
                    codes.push_back(payload.bytes);
                }
            }
            return codes;
        }

        SushiSYCL::Result<ModuleHandle> load_module(CodeBytes code) override
        {
            const std::string text(reinterpret_cast<const char*>(code.data()), code.size());
            const Status status = record_.note("load_module", " " + text);
            if (status != Status::Ok || text == record_.refused_code)
            {
                return status == Status::Ok ? Status::Unsupported : status;
            }
            return static_cast<ModuleHandle>(++record_.last_handle);
        }

        void unload_module(ModuleHandle) noexcept override
        {
            static_cast<void>(record_.note("unload_module"));
        }

        SushiSYCL::Result<FunctionHandle> find_function(ModuleHandle,
                                                        std::string_view name) override
        {
            return record_.create<FunctionHandle>("find_function", " " + std::string(name));
        }

        std::optional<std::size_t> argument_size(FunctionHandle) override
        {
            return record_.argument_size;
        }

        SushiSYCL::Result<SushiSYCL::Runtime::KernelFacts> describe(FunctionHandle) override
        {
            const Status status = record_.note("describe");
            if (status != Status::Ok)
            {
                return status;
            }
            return SushiSYCL::Runtime::KernelFacts{128, 0, 0, 0};
        }

    private:
        DriverRecord& record_;
};
