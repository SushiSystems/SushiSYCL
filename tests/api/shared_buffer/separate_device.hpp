/**************************************************************************/
/* separate_device.hpp                                                    */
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
 * @file separate_device.hpp
 * @brief Opens a device whose memory buffers take for its own.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

#include "backend/host/host_launch.hpp"

/// @brief Is a queue of a host device that is said not to work in the host's memory, so that its
/// buffers have a copy of their own and data really moves.
class SeparateDevice final
{
    public:
        /// @brief Opens the device; its queue runs the commands in @p order.
        explicit SeparateDevice(SushiSYCL::Api::QueueOrder order)
        {
            SushiSYCL::Api::QueueDevice device;
            device.context = context_.get();
            device.heap = &heap_;
            queue_ =
                SushiSYCL::Api::SharedQueue::create(
                    device, {order}, {nullptr, &SeparateDevice::end_nothing, nullptr}, retired_)
                    .value();
        }

        SeparateDevice(const SeparateDevice&) = delete;
        SeparateDevice& operator=(const SeparateDevice&) = delete;
        SeparateDevice(SeparateDevice&&) = delete;
        SeparateDevice& operator=(SeparateDevice&&) = delete;

        ~SeparateDevice()
        {
            queue_->release();
        }

        /// @brief Returns the queue.
        SushiSYCL::Api::SharedQueue& queue() const noexcept
        {
            return *queue_;
        }

    private:
        /// @brief Does nothing: the program hung nothing on the queue.
        static void end_nothing(void* /*data*/)
        {
        }

        std::unique_ptr<SushiSYCL::Runtime::Context> context_ = open_host(2);
        SushiSYCL::Runtime::UsmHeap heap_{*context_};
        SushiSYCL::Api::RetiredObjects retired_;
        SushiSYCL::Api::SharedQueue* queue_;
};
