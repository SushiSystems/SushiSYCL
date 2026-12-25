/**************************************************************************/
/* host_stream.cpp                                                        */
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
 * @file host_stream.cpp
 * @brief Defines a stream of the host device over its lane of commands.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_stream.hpp"

#include <cstdint>
#include <memory>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

#include "host_commands.hpp"
#include "host_log_category.hpp"
#include "host_marker.hpp"

namespace SushiSYCL::HostBackend
{
    namespace
    {
        /// @brief Returns the code of the kernel of @p launch.
        const TargetHost::HostKernel& kernel_of(const Runtime::KernelLaunch& launch) noexcept
        {
            return *static_cast<const TargetHost::HostKernel*>(launch.kernel);
        }

        /// @brief Returns whether the kernel of @p launch was compiled for its form, and logs one
        /// that was not.
        bool has_fitting_form(const Runtime::KernelLaunch& launch)
        {
            const TargetHost::HostKernel& kernel = kernel_of(launch);
            const bool has_groups = Runtime::has_work_groups(launch);
            if (has_groups ? kernel.run_group != nullptr : kernel.run_range != nullptr)
            {
                return true;
            }
            const auto& local = launch.local_range;
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "the kernel was compiled {} work-groups and is launched with groups of "
                         "{}x{}x{}; the launch is refused",
                         has_groups ? "without" : "for", local[0], local[1], local[2]);
            return false;
        }

        /// @brief Returns the command of @p launch, whose kernel object is not copied yet.
        /// @pre @p launch has work-groups.
        GroupCommand group_command_of(const Runtime::KernelLaunch& launch) noexcept
        {
            const auto& global = launch.global_range;
            const auto& local = launch.local_range;
            return {
                {kernel_of(launch).run_group, launch.argument, local, launch.dynamic_local_size},
                {global[0] / local[0], global[1] / local[1], global[2] / local[2]}};
        }

        /// @brief Calls @p add, which gives the lane one command.
        template <typename Add>
        Status give(Add&& add)
        {
            try
            {
                add();
                return Status::Ok;
            }
            catch (const std::bad_alloc&)
            {
                SY_LOG_ERROR(K_HOST_LOG_CATEGORY, "no host memory for a command; it is refused");
                return Status::OutOfHostMemory;
            }
        }
    } // namespace

    HostStream::HostStream(HostWorkers& workers) : lane_(std::make_shared<CommandLane>(workers))
    {
    }

    HostStream::~HostStream()
    {
        lane_->progress()->wait_until(lane_->given());
    }

    Status HostStream::launch(const Runtime::KernelLaunch& launch)
    {
        if (!has_fitting_form(launch))
        {
            return Status::Unsupported;
        }
        return give(
            [this, &launch]
            {
                if (Runtime::has_work_groups(launch))
                {
                    lane_->add_kernel(group_command_of(launch), launch.argument_size,
                                      launch.argument_alignment);
                }
                else
                {
                    lane_->add_kernel(RangeCommand{kernel_of(launch).run_range, launch.argument,
                                                   launch.global_range},
                                      launch.argument_size, launch.argument_alignment);
                }
            });
    }

    Status HostStream::launch_together(const Runtime::KernelLaunch& launch,
                                       ResidentGroups& residents)
    {
        if (!has_fitting_form(launch))
        {
            return Status::Unsupported;
        }
        return give(
            [this, &launch, &residents]
            {
                lane_->add_kernel(ResidentGroupCommand{group_command_of(launch), &residents},
                                  launch.argument_size, launch.argument_alignment);
            });
    }

    Status HostStream::copy(void* destination, const void* source, std::size_t size)
    {
        return give(
            [&]
            {
                lane_->add(CopyCommand{destination, source, size});
            });
    }

    Status HostStream::copy_strided(const Runtime::StridedCopy& copy)
    {
        return give(
            [&]
            {
                lane_->add(copy);
            });
    }

    Status HostStream::set(void* destination, Runtime::SetPattern pattern, std::size_t count)
    {
        return give(
            [&]
            {
                lane_->add(SetCommand{destination, pattern, count});
            });
    }

    Status HostStream::wait_for(const Runtime::Marker& marker)
    {
        const Result<const HostMarker*> own = marker.as_own<HostMarker>();
        if (!own)
        {
            return own.status();
        }
        const HostMarker& point = *own.value();
        if (point.progress() == nullptr || point.progress()->has_reached(point.count()))
        {
            return Status::Ok;
        }
        return give(
            [&]
            {
                lane_->add(WaitCommand{point.progress(), point.count()});
            });
    }

    Status HostStream::record(Runtime::Marker& marker)
    {
        const Result<HostMarker*> own = marker.as_own<HostMarker>();
        if (!own)
        {
            return own.status();
        }
        HostMarker& point = *own.value();
        return give(
            [&]
            {
                const std::uint64_t count = lane_->given() + 1;
                std::shared_ptr<MarkerTime> time = point.create_time();
                lane_->add(RecordCommand{count, time});
                point.move_to(lane_->progress(), count, std::move(time));
            });
    }

    Status HostStream::synchronise()
    {
        lane_->progress()->wait_until(lane_->given());
        return Status::Ok;
    }
} // namespace SushiSYCL::HostBackend
