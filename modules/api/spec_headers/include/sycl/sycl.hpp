/**************************************************************************/
/* sycl.hpp                                                               */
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
 * @file sycl.hpp
 * @brief Includes the whole SYCL interface.
 * @author Mustafa Garip
 * @see modules/api/spec_headers/README.md
 */

#pragma once

// It defines the version of the specification, so it comes first.
#include <SushiSYCL/feature_macros/feature_macros.hpp>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/devices/platform.hpp>
#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/item.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_properties.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/device_allocation.hpp>
#include <SushiSYCL/usm_allocation/host_allocation.hpp>
#include <SushiSYCL/usm_allocation/kind_allocation.hpp>
#include <SushiSYCL/usm_allocation/shared_allocation.hpp>
#include <SushiSYCL/usm_allocation/usm_allocator.hpp>
#include <SushiSYCL/usm_allocation/usm_pointers.hpp>
