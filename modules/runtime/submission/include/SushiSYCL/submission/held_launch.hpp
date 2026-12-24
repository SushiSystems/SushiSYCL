/**************************************************************************/
/* held_launch.hpp                                                        */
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
 * @file held_launch.hpp
 * @brief Declares a launch that owns its kernel object.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <new>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Launches a copy of a kernel object, after the caller's own is gone.
    class HeldLaunch final
    {
        public:
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            /// @brief Copies @p launch and the bytes of its kernel object.
            explicit HeldLaunch(const KernelLaunch& launch);

            /// @brief Gives the launch to @p stream.
            Status run(Stream& stream) const;

            /// @brief Returns the launch, whose kernel object is the copy.
            [[nodiscard]] const KernelLaunch& launch() const noexcept
            {
                return launch_;
            }

            /// @brief Returns the copy of the kernel object, for a change before the launch is given.
            [[nodiscard]] void* argument() noexcept
            {
                return argument_.get();
            }

        private:
            /// @brief Frees bytes that were allocated with an alignment.
            struct FreeAligned
            {
                    std::align_val_t alignment; /**< Holds the alignment. */

                    void operator()(std::byte* bytes) const noexcept
                    {
                        ::operator delete[](bytes, alignment);
                    }
            };

            KernelLaunch launch_;
            std::unique_ptr<std::byte[], FreeAligned> argument_;
    };
} // namespace SushiSYCL::Runtime
