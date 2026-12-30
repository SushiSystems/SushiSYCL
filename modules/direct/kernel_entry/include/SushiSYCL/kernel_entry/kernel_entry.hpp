/**************************************************************************/
/* kernel_entry.hpp                                                       */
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
 * @file kernel_entry.hpp
 * @brief Declares the function the front end turns into a kernel and its launch.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/kernel_entry/front_end.hpp>
#include <SushiSYCL/kernel_entry/kernel_name.hpp>
#include <SushiSYCL/kernel_entry/kernel_slot_of.hpp>
#include <SushiSYCL/status/status.hpp>

#if defined(__SYCL_DEVICE_ONLY__)
#include <SushiSYCL/kernel_entry/device_invoker.hpp>
#endif

#if SUSHISYCL_COMPILES_KERNELS
namespace SushiSYCL
{
    /**
     * @brief Launches one kernel through the receiver of its commands.
     *
     * The receiver's type stays out of this class, since the front end allows one entry point per
     * kernel name and a kernel may be launched through several receivers.
     */
    class KernelEntry final
    {
        public:
            /// @brief Gives @p request to @p commands.
            using Submit = Status (*)(void* commands, const LaunchRequest& request);

            /// @brief Prepares a launch of the size @p request holds.
            KernelEntry(void* commands, Submit submit, const LaunchRequest& request) noexcept
                : commands_(commands), submit_(submit), request_(request)
            {
            }

            /// @brief Is the kernel @p Name in a device pass; the host pass calls
            /// `sycl_kernel_launch` in its place.
            template <typename Name, typename Argument>
            SUSHISYCL_KERNEL_ENTRY_POINT(Name)
            void enter(Argument argument)
            {
#if defined(__SYCL_DEVICE_ONLY__)
                run_on_device<RangeEnd::Passed>(argument);
#else
                static_cast<void>(argument);
#endif
            }

            /// @brief Is the kernel @p Name for a range that fills its groups, without the
            /// comparison with the end; otherwise as `enter`.
            /// @pre `fills_range_groups` holds for the work-items of the launch.
            template <typename Name, typename Argument>
            SUSHISYCL_KERNEL_ENTRY_POINT(FullRange<Name>)
            void enter_full_range(Argument argument)
            {
#if defined(__SYCL_DEVICE_ONLY__)
                run_on_device<RangeEnd::Met>(argument);
#else
                static_cast<void>(argument);
#endif
            }

            /// @brief Returns how the launch ended.
            Status status() const noexcept
            {
                return status_;
            }

        private:
            /// @brief Submits the kernel @p Name with @p argument; the front end calls it.
            template <typename Name, typename Argument>
            void sycl_kernel_launch(const char* /*symbol*/, Argument&& argument)
            {
                request_.kernel = &kernel_slot_of<Name, Argument>;
                request_.argument = &argument;
                request_.argument_size = sizeof(Argument);
                request_.argument_alignment = alignof(Argument);
                status_ = submit_(commands_, request_);
            }

            void* commands_;
            Submit submit_;
            LaunchRequest request_;
            Status status_ = Status::Ok;
    };
} // namespace SushiSYCL
#endif
