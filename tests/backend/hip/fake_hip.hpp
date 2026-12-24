/**************************************************************************/
/* fake_hip.hpp                                                           */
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
 * @file fake_hip.hpp
 * @brief Declares a HIP that records its calls.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/hip/driver_api.hpp>

#include "backend/fake_driver.hpp"

/// @brief Holds what the fake runtime was asked and what it answers.
struct HipRecord : FakeDriverRecord<SushiSYCL::HipBackend::HipTypes>
{
        std::vector<std::string> gpus;           /**< Names the architecture of each device. */
        int current = 0;                         /**< Is the thread's current device. */
        std::array<std::size_t, 4> rows{};       /**< Holds pitches, width and height of a copy. */
        SushiSYCL::HipBackend::HipCopyNode copy; /**< Is the last copy of rows of a graph. */
        std::size_t copied_bytes = 0;            /**< Counts the bytes of its last other copy. */
        SushiSYCL::HipBackend::HipSetNode set;   /**< Is the last set of a graph. */
};

/// @brief Returns the record of the running test.
inline HipRecord& hip_record()
{
    static HipRecord record;
    return record;
}

/// @brief Fills in the nodes that copy and set memory.
inline void add_fake_nodes(SushiSYCL::HipBackend::HipApi& api)
{
    using namespace SushiSYCL::HipBackend;
    api.graph_add_memcpy_node_1d = [](void** node, void*, void* const*, std::size_t count, void*,
                                      const void*, std::size_t size, int)
    {
        *node = &fake_handle;
        hip_record().earlier.push_back(count);
        hip_record().copied_bytes = size;
        return hip_record().answer("graph_add_memcpy_node_1d");
    };
    api.graph_add_memcpy_node =
        [](void** node, void*, void* const*, std::size_t count, const HipCopyNode* copy)
    {
        *node = &fake_handle;
        hip_record().earlier.push_back(count);
        hip_record().copy = *copy;
        return hip_record().answer("graph_add_memcpy_node");
    };
    api.graph_add_memset_node =
        [](void** node, void*, void* const*, std::size_t count, const HipSetNode* set)
    {
        *node = &fake_handle;
        hip_record().earlier.push_back(count);
        hip_record().set = *set;
        return hip_record().answer("graph_add_memset_node");
    };
    api.graph_exec_memcpy_node_set_params_1d =
        [](void*, void*, void*, const void*, std::size_t size, int)
    {
        hip_record().copied_bytes = size;
        return hip_record().answer("graph_exec_memcpy_node_set_params_1d");
    };
    api.graph_exec_memset_node_set_params = [](void*, void*, const HipSetNode* set)
    {
        hip_record().set = *set;
        return hip_record().answer("graph_exec_memset_node_set_params");
    };
}

/// @brief Clears the record and returns the functions that write to it, for one `gfx1036`.
inline std::shared_ptr<const SushiSYCL::HipBackend::HipApi> fake_hip()
{
    using namespace SushiSYCL::HipBackend;
    hip_record() = {};
    hip_record().peer_atomics = K_PEER_ATOMICS;
    hip_record().gpus = {"gfx1036"};
    hip_record().attributes = {{static_cast<int>(HipAttribute::SubGroupSize), 32}};
    auto api = std::make_shared<HipApi>();
    add_fake_functions<hip_record>(*api);
    add_fake_nodes(*api);
    api->get_version = [](int* version)
    {
        *version = 60241133;
        return 0;
    };
    api->device_get_count = [](int* count)
    {
        *count = static_cast<int>(hip_record().gpus.size());
        return 0;
    };
    api->get_device_properties = [](HipDeviceProperties* properties, int device)
    {
        const std::string& name = hip_record().gpus[static_cast<std::size_t>(device)];
        std::memcpy(properties->architecture, name.c_str(), name.size() + 1);
        return 0;
    };
    api->get_device = [](int* device)
    {
        *device = hip_record().current;
        return 0;
    };
    api->set_device = [](int device)
    {
        const int error = hip_record().answer("set_device");
        hip_record().current = error == 0 ? device : hip_record().current;
        return error;
    };
    api->memcpy_2d_async = [](void*, std::size_t destination_pitch, const void*,
                              std::size_t source_pitch, std::size_t width, std::size_t height, int,
                              void*)
    {
        hip_record().rows = {destination_pitch, source_pitch, width, height};
        return hip_record().answer("memcpy_2d_async");
    };
    return api;
}
