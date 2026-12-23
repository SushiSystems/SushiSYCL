/**************************************************************************/
/* context.hpp                                                            */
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
 * @file context.hpp
 * @brief Declares what a device's streams, memory and code belong to.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <memory>
#include <string_view>

#include <SushiSYCL/backend_interface/kernel_loader.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Creates and outlives the streams, the markers and the memory of one device.
     *
     * Any thread may call it.
     */
    class Context
    {
        public:
            virtual ~Context() = default;

            /// @brief Creates a stream with nothing in it.
            [[nodiscard]] virtual Result<std::unique_ptr<Stream>> create_stream() = 0;

            /// @brief Creates a marker nobody has recorded.
            [[nodiscard]] virtual Result<std::unique_ptr<Marker>>
            create_marker(MarkerTiming timing) = 0;

            /// @brief Returns the allocator of the device.
            [[nodiscard]] virtual Memory& memory() noexcept = 0;

            /// @brief Returns what makes a program's kernels ready for the device.
            [[nodiscard]] virtual KernelLoader& kernels() noexcept = 0;

            /**
             * @brief Returns the interface of a feature only some backends have, or null without it.
             *
             * @tparam Capability An abstract class with its name in `K_CAPABILITY_NAME`.
             */
            template <typename Capability>
            [[nodiscard]] Capability* capability() noexcept
            {
                return static_cast<Capability*>(find_capability(Capability::K_CAPABILITY_NAME));
            }

        private:
            /// @brief Returns the object behind the capability @p name, converted to a pointer to
            /// the capability's own class first, or null.
            [[nodiscard]] virtual void* find_capability(std::string_view name) noexcept = 0;
    };
} // namespace SushiSYCL::Runtime
