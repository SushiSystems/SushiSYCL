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
        const auto& kernel = *static_cast<const TargetHost::HostKernel*>(launch.kernel);
        const auto& local = launch.local_range;
        const bool has_groups = Runtime::has_work_groups(launch);
        if (has_groups ? kernel.run_group == nullptr : kernel.run_range == nullptr)
        {
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "the kernel was compiled {} work-groups and is launched with groups of "
                         "{}x{}x{}; the launch is refused",
                         has_groups ? "without" : "for", local[0], local[1], local[2]);
            return Status::Unsupported;
        }
        return give(
            [this, &kernel, &launch, &local, has_groups]
            {
                const auto& global = launch.global_range;
                if (has_groups)
                {
                    lane_->add_kernel(
                        GroupCommand{
                            {kernel.run_group, launch.argument, local, launch.dynamic_local_size},
                            {global[0] / local[0], global[1] / local[1], global[2] / local[2]}},
                        launch.argument_size, launch.argument_alignment);
                }
                else
                {
                    lane_->add_kernel(RangeCommand{kernel.run_range, launch.argument, global},
                                      launch.argument_size, launch.argument_alignment);
                }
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
        const auto& point = static_cast<const HostMarker&>(marker);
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
        auto& point = static_cast<HostMarker&>(marker);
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
