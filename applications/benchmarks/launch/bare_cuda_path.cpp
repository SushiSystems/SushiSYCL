/**************************************************************************/
/* bare_cuda_path.cpp                                                     */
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
 * @file bare_cuda_path.cpp
 * @brief Implements the loop over `cuLaunchKernel` that the other paths are read against.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#include "bare_cuda_path.hpp"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>

namespace LaunchBenchmark
{
    namespace
    {
        using SushiSYCL::CudaBackend::CudaApi;
        using SushiSYCL::NamedFunction;
        using SushiSYCL::CudaBackend::K_LAUNCH_END;
        using SushiSYCL::CudaBackend::LoadedCudaApi;
        using SushiSYCL::CudaInterface::K_LAUNCH_BUFFER;
        using SushiSYCL::CudaInterface::K_LAUNCH_SIZE;
        using SushiSYCL::CudaInterface::K_STREAM_NON_BLOCKING;

        /// @brief Returns the PTX of a kernel that takes @p argument_size bytes and does nothing.
        std::string empty_kernel(std::size_t argument_size)
        {
            return ".version 8.0\n.target sm_70\n.address_size 64\n"
                   ".visible .entry empty_kernel(.param .align 8 .b8 object[" +
                   std::to_string(argument_size) + "])\n{\n    ret;\n}\n";
        }

        /// @brief Calls @p function, prints its name when it fails and returns whether it did not.
        template <typename Signature, typename... Arguments>
        bool succeeds(const NamedFunction<Signature>& function, Arguments... arguments)
        {
            const int error = function(arguments...);
            if (error != 0)
            {
                std::cerr << "bare: " << function.name() << " failed with CUDA error " << error
                          << '\n';
            }
            return error == 0;
        }

        /// @brief Owns the stream and the module the loop launches with.
        class BareCudaPath final : public LaunchPath
        {
            public:
                /// @brief Launches on the device number @p device of @p api.
                BareCudaPath(std::shared_ptr<const CudaApi> api, int device,
                             const BareCudaLaunch& launch)
                    : api_(std::move(api)),
                      device_(device),
                      argument_(launch.argument_size),
                      argument_size_(launch.argument_size),
                      group_size_(static_cast<unsigned>(launch.group_size))
                {
                }

                BareCudaPath(const BareCudaPath&) = delete;
                BareCudaPath& operator=(const BareCudaPath&) = delete;
                BareCudaPath(BareCudaPath&&) = delete;
                BareCudaPath& operator=(BareCudaPath&&) = delete;

                ~BareCudaPath() override
                {
                    if (stream_ != nullptr)
                    {
                        api_->stream_destroy(stream_);
                    }
                    if (module_ != nullptr)
                    {
                        api_->module_unload(module_);
                    }
                    if (context_ != nullptr)
                    {
                        api_->primary_context_release(device_);
                    }
                }

                /// @brief Enters the context, loads the kernel and opens the stream.
                [[nodiscard]] bool open()
                {
                    const std::string code = empty_kernel(argument_size_);
                    return succeeds(api_->primary_context_retain, &context_, device_) &&
                           succeeds(api_->context_set_current, context_) &&
                           succeeds(api_->module_load_data_ex, &module_, code.c_str(), 0U, nullptr,
                                    nullptr) &&
                           succeeds(api_->module_get_function, &function_, module_,
                                    "empty_kernel") &&
                           succeeds(api_->stream_create, &stream_, K_STREAM_NON_BLOCKING);
                }

                std::string_view name() const noexcept override
                {
                    return "bare_cuLaunchKernel";
                }

                bool launch() override
                {
                    std::array<void*, 5> extra{
                        reinterpret_cast<void*>(K_LAUNCH_BUFFER), argument_.data(),
                        reinterpret_cast<void*>(K_LAUNCH_SIZE), &argument_size_,
                        reinterpret_cast<void*>(K_LAUNCH_END)};
                    return api_->launch_kernel(function_, 1, 1, 1, group_size_, 1, 1, 0, stream_,
                                               nullptr, extra.data()) == 0;
                }

                bool wait() override
                {
                    return api_->stream_synchronize(stream_) == 0;
                }

            private:
                std::shared_ptr<const CudaApi> api_;
                int device_;
                std::vector<std::byte> argument_;
                std::size_t argument_size_;
                unsigned group_size_;
                void* context_ = nullptr;
                void* module_ = nullptr;
                void* function_ = nullptr;
                void* stream_ = nullptr;
        };

        /// @brief Returns the number CUDA has for the device @p uuid names, or -1.
        int find_device(const CudaApi& api, const std::array<std::uint8_t, 16>& uuid)
        {
            int count = 0;
            if (!succeeds(api.init, 0U) || !succeeds(api.device_get_count, &count))
            {
                return -1;
            }
            for (int ordinal = 0; ordinal < count; ++ordinal)
            {
                int device = 0;
                std::array<std::uint8_t, 16> found{};
                if (api.device_get(&device, ordinal) == 0 &&
                    api.device_get_uuid(&found, device) == 0 && found == uuid)
                {
                    return device;
                }
            }
            std::cerr << "bare: CUDA lists no device with the UUID of the queue\n";
            return -1;
        }
    } // namespace

    std::unique_ptr<LaunchPath> open_bare_cuda_path(const LoadedCudaApi& driver,
                                                    const BareCudaLaunch& launch)
    {
        if (driver.table == nullptr)
        {
            std::cerr << "bare: " << driver.problem << '\n';
            return nullptr;
        }
        const int device = find_device(*driver.table, launch.uuid);
        if (device < 0)
        {
            return nullptr;
        }
        auto path = std::make_unique<BareCudaPath>(driver.table, device, launch);
        return path->open() ? std::move(path) : nullptr;
    }
} // namespace LaunchBenchmark
