/**************************************************************************/
/* recording_context.hpp                                                  */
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
 * @file recording_context.hpp
 * @brief Declares the context over one recording.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#pragma once

#include <map>
#include <memory>
#include <string_view>
#include <type_traits>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/kernel_loader.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/recording_backend/recording_memory.hpp>
#include <SushiSYCL/recording_backend/recording_module_cache.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::RecordingBackend
{
    /// @brief Creates streams and markers that share its recording; any thread may call it, and a
    /// stream belongs to one thread at a time.
    class RecordingContext final : public Runtime::Context
    {
        public:
            RecordingContext() noexcept;

            [[nodiscard]] Result<std::unique_ptr<Runtime::Stream>> create_stream() override;
            [[nodiscard]] Result<std::unique_ptr<Runtime::Marker>>
            create_marker(Runtime::MarkerTiming timing) override;
            RecordingMemory& memory() noexcept override;

            Runtime::KernelLoader& kernels() noexcept override;

            /// @brief Returns the answers and the calls of the context.
            [[nodiscard]] Recording& recording() noexcept;

            /// @brief Lets the context have @p capability, which outlives it.
            /// @tparam Capability The interface a caller asks for, named by the caller.
            template <typename Capability>
            void offer(std::type_identity_t<Capability>& capability)
            {
                capabilities_.insert_or_assign(Capability::K_CAPABILITY_NAME, &capability);
            }

            /// @brief Finds kernels through @p loader, which outlives the context, from now on.
            void load_with(Runtime::KernelLoader& loader) noexcept;

        private:
            void* find_capability(std::string_view name) noexcept override;

            Recording recording_;
            RecordingMemory memory_;
            RecordingModuleCache modules_;
            Runtime::KernelLoader* kernels_ = &modules_;
            std::map<std::string_view, void*> capabilities_;
    };
} // namespace SushiSYCL::RecordingBackend
