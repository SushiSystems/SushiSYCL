/**************************************************************************/
/* recording_module_cache.cpp                                             */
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
 * @file recording_module_cache.cpp
 * @brief Writes the calls of a loader of device code down.
 * @author Mustafa Garip
 */

#include <SushiSYCL/recording_backend/recording_module_cache.hpp>

#include <mutex>
#include <string>

namespace SushiSYCL::RecordingBackend
{
    RecordingModuleCache::RecordingModuleCache(Recording& recording) noexcept
        : recording_(recording)
    {
    }

    Result<Runtime::KernelHandle> RecordingModuleCache::find_kernel(const DeviceImage::Image& image,
                                                                    std::string_view name)
    {
        const std::scoped_lock lock(recording_.writing);
        recording_.calls.push_back("find " + std::string(name));
        if (!recording_.kernels.empty())
        {
            const Status answer = recording_.kernels.front();
            recording_.kernels.pop_front();
            if (answer != Status::Ok)
            {
                return answer;
            }
        }
        return static_cast<Runtime::KernelHandle>(&image);
    }

    Result<Runtime::KernelFacts> RecordingModuleCache::describe(Runtime::KernelHandle /*kernel*/)
    {
        return recording_.kernel_facts;
    }

    void RecordingModuleCache::release(const DeviceImage::Image& /*image*/) noexcept
    {
        const std::scoped_lock lock(recording_.writing);
        recording_.calls.emplace_back("release image");
    }
} // namespace SushiSYCL::RecordingBackend
