/**************************************************************************/
/* kernel_registry.hpp                                                    */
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
 * @file kernel_registry.hpp
 * @brief Declares the table that finds the code of a kernel for a device.
 * @author Mustafa Garip
 * @see modules/runtime/kernel_registry/README.md
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <mutex>
#include <span>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/kernel_loader.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Keeps the device images of the loaded binaries and finds kernels in them.
     *
     * Any thread may call it. `add` and `remove` call no backend, so a binary may use them while it
     * loads and unloads.
     */
    class KernelRegistry final
    {
        public:
            KernelRegistry();
            KernelRegistry(const KernelRegistry&) = delete;
            KernelRegistry& operator=(const KernelRegistry&) = delete;
            KernelRegistry(KernelRegistry&&) = delete;
            KernelRegistry& operator=(KernelRegistry&&) = delete;
            ~KernelRegistry();

            /**
             * @brief Adds the image of one source of @p binary.
             *
             * @param bytes The image, which stays where it is until `remove`.
             * @return `Status::Unsupported` for bytes that are no image this version reads.
             */
            Status add(const void* binary, std::span<const std::byte> bytes);

            /**
             * @brief Forgets the image that starts at @p bytes; one nobody added is ignored.
             *
             * The next call that has to look a kernel up unloads its code.
             *
             * @pre No command that runs a kernel of the image is still under way.
             */
            void remove(const std::byte* bytes) noexcept;

            /**
             * @brief Returns the handle of the kernel of @p slot, and keeps it there.
             *
             * @param position The position of the device in the runtime's list.
             * @param context The context of that device.
             * @return `Status::Unsupported` when the kernel was not compiled for the device.
             */
            [[nodiscard]] Result<KernelHandle> find(KernelSlot& slot, std::size_t position,
                                                    Context& context)
            {
                if (position < KernelSlot::K_DEVICES)
                {
                    const std::atomic_ref<KernelHandle> known(slot.handles[position]);
                    if (const KernelHandle handle = known.load(std::memory_order_acquire))
                    {
                        return handle;
                    }
                }
                return look_up(slot, position, context);
            }

        private:
            struct Unit;

            /// @brief Finds the handle of @p slot without the slot's own copy, and stores it there.
            Result<KernelHandle> look_up(KernelSlot& slot, std::size_t position, Context& context);

            /// @brief Gives @p loader every form of the kernel of @p slot and returns its answer.
            Result<KernelHandle> load(const KernelSlot& slot, KernelLoader& loader);

            /// @brief Returns the images of @p binary that hold @p name, and notes that @p loader
            /// may load them.
            std::vector<std::shared_ptr<Unit>> units_with(const void* binary, std::string_view name,
                                                          KernelLoader& loader);

            /// @brief Unloads the code of the images removed since the last call.
            void unload_removed();

            std::mutex mutex_;
            std::vector<std::shared_ptr<Unit>> units_;
            // It has room for every unit, so `remove` never allocates.
            std::vector<std::shared_ptr<Unit>> removed_;
    };
} // namespace SushiSYCL::Runtime
