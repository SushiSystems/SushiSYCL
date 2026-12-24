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
 * @brief Declares a HIP runtime for tests that writes its calls down and runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/hip/driver_api.hpp>
#include <SushiSYCL/gpu_driver/external_descriptions.hpp>

/// @brief Holds what the fake runtime was asked and what it answers.
struct HipRecord
{
        std::vector<std::string> calls;      /**< Lists the calls in order. */
        std::map<std::string, int> failures; /**< Names the calls that fail, and with what. */
        std::map<int, int> attributes;       /**< Answers for the devices, by number. */
        std::vector<std::string> gpus;       /**< Names the architecture of each device. */
        int current = 0;                     /**< Is the thread's current device. */
        std::size_t free_bytes = 0;          /**< Is the free memory of each device. */
        std::array<unsigned, 7> launch{};    /**< Holds the sizes of the last launch. */
        std::vector<std::byte> argument;     /**< Holds the bytes of its kernel object. */
        std::uintptr_t launch_end = 0;       /**< Is the word that ended its options. */
        const void* parameter = nullptr;     /**< Is where a cooperative launch has its object. */
        std::array<std::size_t, 4> rows{};   /**< Holds pitches, width and height of a copy. */
        SushiSYCL::GpuBackend::MemoryHandleDescription memory;       /**< Is the last import. */
        SushiSYCL::GpuBackend::SemaphoreHandleDescription semaphore; /**< Is the last import. */
        SushiSYCL::GpuBackend::SemaphoreUse use; /**< Is the last wait or signal. */
        bool reaches_peers = true;               /**< Says that memory of peers can be opened. */
        std::array<std::byte, 64> shared{};      /**< Is memory of another interface. */
        int peer = -1;                           /**< Is the last peer opened or closed. */
        std::vector<std::size_t> earlier;        /**< Counts what each node of a graph waits for. */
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

/// @brief Writes @p call down and returns how it ends.
inline int answer_hip(const char* call)
{
    HipRecord& record = hip_record();
    record.calls.emplace_back(call);
    const auto failure = record.failures.find(call);
    return failure == record.failures.end() ? 0 : failure->second;
}

/// @brief Counts how often @p call was made.
inline std::size_t hip_calls_of(std::string_view call)
{
    return static_cast<std::size_t>(std::ranges::count(hip_record().calls, call));
}

/// @brief Fills in the functions that share memory and semaphores and open peers.
inline void add_fake_sharing(SushiSYCL::HipBackend::HipApi& api)
{
    using namespace SushiSYCL::GpuBackend;
    static int handle = 0;
    api.import_external_memory = [](void** memory, const MemoryHandleDescription* description)
    {
        hip_record().memory = *description;
        *memory = &handle;
        return answer_hip("import_external_memory");
    };
    api.external_memory_get_mapped_buffer =
        [](void** address, void*, const MemoryPartDescription* part)
    {
        *address = hip_record().shared.data() + part->offset;
        return answer_hip("external_memory_get_mapped_buffer");
    };
    api.destroy_external_memory = [](void*)
    {
        return answer_hip("destroy_external_memory");
    };
    api.import_external_semaphore =
        [](void** semaphore, const SemaphoreHandleDescription* description)
    {
        hip_record().semaphore = *description;
        *semaphore = &handle;
        return answer_hip("import_external_semaphore");
    };
    api.wait_external_semaphores = [](void* const*, const SemaphoreUse* uses, unsigned count, void*)
    {
        hip_record().use = uses[count - 1];
        return answer_hip("wait_external_semaphores");
    };
    api.signal_external_semaphores =
        [](void* const*, const SemaphoreUse* uses, unsigned count, void*)
    {
        hip_record().use = uses[count - 1];
        return answer_hip("signal_external_semaphores");
    };
    api.destroy_external_semaphore = [](void*)
    {
        return answer_hip("destroy_external_semaphore");
    };
    api.device_can_access_peer = [](int* answer, int device, int peer)
    {
        *answer = hip_record().reaches_peers && device != peer ? 1 : 0;
        return answer_hip("device_can_access_peer");
    };
    api.device_get_p2p_attribute = [](int* value, int attribute, int, int)
    {
        // Of all its attributes the link has this one alone.
        *value = attribute == SushiSYCL::HipBackend::K_PEER_ATOMICS ? 1 : 0;
        return answer_hip("device_get_p2p_attribute");
    };
    api.enable_peer_access = [](int peer, unsigned)
    {
        hip_record().peer = peer;
        return answer_hip("enable_peer_access");
    };
    api.disable_peer_access = [](int peer)
    {
        hip_record().peer = peer;
        return answer_hip("disable_peer_access");
    };
}

/// @brief Writes down the sizes and the kernel object of a launch, given through @p extra.
inline void note_hip_launch(const std::array<unsigned, 7>& launch, void** extra)
{
    HipRecord& record = hip_record();
    record.launch = launch;
    const auto* const bytes = static_cast<const std::byte*>(extra[1]);
    record.argument.assign(bytes, bytes + *static_cast<const std::size_t*>(extra[3]));
    record.launch_end = reinterpret_cast<std::uintptr_t>(extra[4]);
}

/// @brief Returns the counts and the sizes of the groups of @p launch and its local memory.
inline std::array<unsigned, 7> sizes_of(const SushiSYCL::HipBackend::HipKernelNode& launch)
{
    return {launch.counts[0], launch.counts[1], launch.counts[2],   launch.sizes[0],
            launch.sizes[1],  launch.sizes[2],  launch.shared_bytes};
}

/// @brief Fills in the functions that build, change and launch graphs.
inline void add_fake_graphs(SushiSYCL::HipBackend::HipApi& api)
{
    using namespace SushiSYCL::HipBackend;
    static int handle = 0;
    api.graph_create = [](void** graph, unsigned)
    {
        *graph = &handle;
        return answer_hip("graph_create");
    };
    api.graph_destroy = [](void*)
    {
        return answer_hip("graph_destroy");
    };
    api.graph_add_empty_node = [](void** node, void*, void* const*, std::size_t count)
    {
        *node = &handle;
        hip_record().earlier.push_back(count);
        return answer_hip("graph_add_empty_node");
    };
    api.graph_add_kernel_node =
        [](void** node, void*, void* const*, std::size_t count, const HipKernelNode* launch)
    {
        *node = &handle;
        hip_record().earlier.push_back(count);
        note_hip_launch(sizes_of(*launch), launch->extra);
        return answer_hip("graph_add_kernel_node");
    };
    api.graph_add_memcpy_node_1d = [](void** node, void*, void* const*, std::size_t count, void*,
                                      const void*, std::size_t size, int)
    {
        *node = &handle;
        hip_record().earlier.push_back(count);
        hip_record().copied_bytes = size;
        return answer_hip("graph_add_memcpy_node_1d");
    };
    api.graph_add_memcpy_node =
        [](void** node, void*, void* const*, std::size_t count, const HipCopyNode* copy)
    {
        *node = &handle;
        hip_record().earlier.push_back(count);
        hip_record().copy = *copy;
        return answer_hip("graph_add_memcpy_node");
    };
    api.graph_add_memset_node =
        [](void** node, void*, void* const*, std::size_t count, const HipSetNode* set)
    {
        *node = &handle;
        hip_record().earlier.push_back(count);
        hip_record().set = *set;
        return answer_hip("graph_add_memset_node");
    };
    api.graph_instantiate = [](void** launch, void*, void**, char*, std::size_t)
    {
        *launch = &handle;
        return answer_hip("graph_instantiate");
    };
    api.graph_exec_kernel_node_set_params = [](void*, void*, const HipKernelNode* launch)
    {
        note_hip_launch(sizes_of(*launch), launch->extra);
        return answer_hip("graph_exec_kernel_node_set_params");
    };
    api.graph_exec_memcpy_node_set_params_1d =
        [](void*, void*, void*, const void*, std::size_t size, int)
    {
        hip_record().copied_bytes = size;
        return answer_hip("graph_exec_memcpy_node_set_params_1d");
    };
    api.graph_exec_memset_node_set_params = [](void*, void*, const HipSetNode* set)
    {
        hip_record().set = *set;
        return answer_hip("graph_exec_memset_node_set_params");
    };
    api.graph_launch = [](void*, void*)
    {
        return answer_hip("graph_launch");
    };
    api.graph_exec_destroy = [](void*)
    {
        return answer_hip("graph_exec_destroy");
    };
}

/// @brief Clears the record and returns the functions that write to it, for one `gfx1036`.
inline std::shared_ptr<const SushiSYCL::HipBackend::HipApi> fake_hip()
{
    using SushiSYCL::HipBackend::HipAttribute;
    using SushiSYCL::HipBackend::HipDeviceProperties;
    static int handles = 0;
    hip_record() = {};
    hip_record().gpus = {"gfx1036"};
    hip_record().attributes = {{static_cast<int>(HipAttribute::SubGroupSize), 32}};
    auto api = std::make_shared<SushiSYCL::HipBackend::HipApi>();
    api->init = [](unsigned)
    {
        return answer_hip("init");
    };
    api->runtime_get_version = [](int* version)
    {
        *version = 60241133;
        return 0;
    };
    api->get_error_name = [](int, const char** name)
    {
        *name = "hipErrorOfTheTest";
        return 0;
    };
    api->get_error_string = [](int, const char** text)
    {
        *text = "words of the test";
        return 0;
    };
    api->get_device_count = [](int* count)
    {
        *count = static_cast<int>(hip_record().gpus.size());
        return 0;
    };
    api->device_get_name = [](char* name, int, int)
    {
        std::memcpy(name, "Test GPU", sizeof "Test GPU");
        return 0;
    };
    api->device_total_mem = [](std::size_t* bytes, int)
    {
        *bytes = std::size_t{1} << 30;
        return 0;
    };
    api->device_get_attribute = [](int* value, int attribute, int)
    {
        const auto found = hip_record().attributes.find(attribute);
        *value = found == hip_record().attributes.end() ? 0 : found->second;
        return 0;
    };
    api->device_get_uuid = [](std::array<std::uint8_t, 16>* uuid, int device)
    {
        uuid->fill(static_cast<std::uint8_t>(0xa0 + device));
        return answer_hip("device_get_uuid");
    };
    api->device_get_pci_bus_id = [](char* text, int, int)
    {
        std::memcpy(text, "0000:0c:00.0", sizeof "0000:0c:00.0");
        return answer_hip("device_get_pci_bus_id");
    };
    api->mem_get_info = [](std::size_t* free, std::size_t* total)
    {
        *free = hip_record().free_bytes;
        *total = std::size_t{1} << 30;
        return answer_hip("mem_get_info");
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
        hip_record().current = device;
        return answer_hip("set_device");
    };
    api->stream_create = [](void** stream, unsigned)
    {
        *stream = &handles;
        return answer_hip("stream_create");
    };
    api->event_query = [](void*)
    {
        return answer_hip("event_query");
    };
    api->malloc_device = [](void** pointer, std::size_t)
    {
        *pointer = &handles;
        return answer_hip("malloc_device");
    };
    api->malloc_managed = [](void** pointer, std::size_t, unsigned)
    {
        *pointer = &handles;
        return answer_hip("malloc_managed");
    };
    api->free_device = [](void*)
    {
        return answer_hip("free_device");
    };
    api->host_malloc = [](void** pointer, std::size_t, unsigned)
    {
        *pointer = &handles;
        return answer_hip("host_malloc");
    };
    api->host_free = [](void*)
    {
        return answer_hip("host_free");
    };
    api->memcpy_2d_async = [](void*, std::size_t destination_pitch, const void*,
                              std::size_t source_pitch, std::size_t width, std::size_t height, int,
                              void*)
    {
        hip_record().rows = {destination_pitch, source_pitch, width, height};
        return answer_hip("memcpy_2d_async");
    };
    api->memset_d8_async = [](void*, unsigned char, std::size_t, void*)
    {
        return answer_hip("memset_d8_async");
    };
    api->memset_d16_async = [](void*, unsigned short, std::size_t, void*)
    {
        return answer_hip("memset_d16_async");
    };
    api->memset_d32_async = [](void*, int, std::size_t, void*)
    {
        return answer_hip("memset_d32_async");
    };
    api->launch_kernel = [](void*, unsigned count_x, unsigned count_y, unsigned count_z,
                            unsigned size_x, unsigned size_y, unsigned size_z,
                            unsigned shared_bytes, void*, void**, void** extra)
    {
        note_hip_launch({count_x, count_y, count_z, size_x, size_y, size_z, shared_bytes}, extra);
        return answer_hip("launch_kernel");
    };
    api->launch_cooperative_kernel = [](void*, unsigned count_x, unsigned count_y, unsigned count_z,
                                        unsigned size_x, unsigned size_y, unsigned size_z,
                                        unsigned shared_bytes, void*, void** parameters)
    {
        HipRecord& record = hip_record();
        record.launch = {count_x, count_y, count_z, size_x, size_y, size_z, shared_bytes};
        record.parameter = parameters[0];
        return answer_hip("launch_cooperative_kernel");
    };
    api->func_get_attribute = [](int* value, int attribute, void*)
    {
        // Every kernel takes groups of 640 work-items that keep 16 bytes each.
        *value = attribute == 0 ? 640 : 16;
        return answer_hip("func_get_attribute");
    };
    api->occupancy_max_active_blocks = [](int* count, void*, int block_size, std::size_t)
    {
        // A compute unit holds 256 work-items of any kernel.
        *count = 256 / block_size;
        return answer_hip("occupancy_max_active_blocks");
    };
    add_fake_sharing(*api);
    add_fake_graphs(*api);
    return api;
}
