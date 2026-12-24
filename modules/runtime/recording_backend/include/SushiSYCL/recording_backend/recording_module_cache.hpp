/**************************************************************************/
/* recording_module_cache.hpp                                             */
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
 * @file recording_module_cache.hpp
 * @brief Declares a loader of device code that writes its calls down.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#pragma once

#include <string_view>

#include <SushiSYCL/backend_interface/module_cache.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::RecordingBackend
{
    /// @brief Finds every kernel the recording lets it find; its handle is the image's address.
    class RecordingModuleCache final : public Runtime::ModuleCache
    {
        public:
            /// @brief Writes to @p recording, which outlives the cache.
            explicit RecordingModuleCache(Recording& recording) noexcept;

            [[nodiscard]] Result<Runtime::KernelHandle> find_kernel(const DeviceImage::Image& image,
                                                                    std::string_view name) override;

            /// @brief Returns the facts the recording holds, whatever @p kernel is.
            [[nodiscard]] Result<Runtime::KernelFacts>
            describe(Runtime::KernelHandle kernel) override;

            void release(const DeviceImage::Image& image) noexcept override;

        private:
            Recording& recording_;
    };
} // namespace SushiSYCL::RecordingBackend
