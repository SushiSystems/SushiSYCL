/**************************************************************************/
/* fake_cuda.hpp                                                          */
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
 * @file fake_cuda.hpp
 * @brief Declares a CUDA driver for tests that writes its calls down and runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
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

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/gpu_driver/external_descriptions.hpp>

/// @brief Holds what the fake driver was asked and what it answers.
struct CudaRecord
{
        std::vector<std::string> calls;      /**< Lists the calls in order. */
        std::map<std::string, int> failures; /**< Names the calls that fail, and with what. */
        std::map<int, int> attributes;       /**< Answers for the device, by number. */
        std::map<SushiSYCL::CudaBackend::CudaAddress, unsigned>
            memory_types;                         /**< Knows the memory of the driver. */
        int device_count = 1;                     /**< Counts the devices. */
        std::size_t free_bytes = 0;               /**< Is the free memory of each. */
        void* current = nullptr;                  /**< Is the thread's current context. */
        std::array<unsigned, 7> launch{};         /**< Holds the sizes of the last launch. */
        std::vector<std::byte> argument;          /**< Holds the bytes of its kernel object. */
        const void* parameter = nullptr;          /**< Is where a cooperative launch has it. */
        SushiSYCL::CudaBackend::CudaRowCopy rows; /**< Is the last copy of rows. */
        SushiSYCL::GpuBackend::MemoryHandleDescription memory;       /**< Is the last import. */
        SushiSYCL::GpuBackend::SemaphoreHandleDescription semaphore; /**< Is the last import. */
        SushiSYCL::GpuBackend::SemaphoreUse use; /**< Is the last wait or signal. */
        bool reaches_peers = true;               /**< Says that memory of peers can be opened. */
        const void* peer = nullptr;              /**< Is the last context opened or closed. */
        std::vector<std::size_t> earlier;        /**< Counts what each node of a graph waits for. */
        SushiSYCL::CudaBackend::CudaCopyNode copy; /**< Is the last copy of a graph. */
        SushiSYCL::CudaBackend::CudaSetNode set;   /**< Is the last set of a graph. */
};

/// @brief Returns the record of the running test.
inline CudaRecord& cuda_record()
{
    static CudaRecord record;
    return record;
}

/// @brief Writes @p call down and returns how it ends.
inline int answer_cuda(const char* call)
{
    CudaRecord& record = cuda_record();
    record.calls.emplace_back(call);
    const auto failure = record.failures.find(call);
    return failure == record.failures.end() ? 0 : failure->second;
}

/// @brief Counts how often @p call was made.
inline std::size_t cuda_calls_of(std::string_view call)
{
    return static_cast<std::size_t>(std::ranges::count(cuda_record().calls, call));
}

/// @brief Is where imported memory starts for the device.
inline constexpr SushiSYCL::CudaBackend::CudaAddress K_MAPPED_ADDRESS = 4096;

/// @brief Fills in the functions that share memory and semaphores and open peers.
inline void add_fake_sharing(SushiSYCL::CudaBackend::CudaApi& api)
{
    using namespace SushiSYCL::GpuBackend;
    static int handle = 0;
    api.import_external_memory = [](void** memory, const MemoryHandleDescription* description)
    {
        cuda_record().memory = *description;
        *memory = &handle;
        return answer_cuda("import_external_memory");
    };
    api.external_memory_get_mapped_buffer =
        [](SushiSYCL::CudaBackend::CudaAddress* address, void*, const MemoryPartDescription* part)
    {
        *address = K_MAPPED_ADDRESS + part->offset;
        return answer_cuda("external_memory_get_mapped_buffer");
    };
    api.destroy_external_memory = [](void*)
    {
        return answer_cuda("destroy_external_memory");
    };
    api.import_external_semaphore =
        [](void** semaphore, const SemaphoreHandleDescription* description)
    {
        cuda_record().semaphore = *description;
        *semaphore = &handle;
        return answer_cuda("import_external_semaphore");
    };
    api.wait_external_semaphores = [](void* const*, const SemaphoreUse* uses, unsigned count, void*)
    {
        cuda_record().use = uses[count - 1];
        return answer_cuda("wait_external_semaphores");
    };
    api.signal_external_semaphores =
        [](void* const*, const SemaphoreUse* uses, unsigned count, void*)
    {
        cuda_record().use = uses[count - 1];
        return answer_cuda("signal_external_semaphores");
    };
    api.destroy_external_semaphore = [](void*)
    {
        return answer_cuda("destroy_external_semaphore");
    };
    api.device_can_access_peer = [](int* answer, int device, int peer)
    {
        *answer = cuda_record().reaches_peers && device != peer ? 1 : 0;
        return answer_cuda("device_can_access_peer");
    };
    api.device_get_p2p_attribute = [](int* value, int attribute, int, int)
    {
        // Of all its attributes the link has this one alone.
        *value = attribute == SushiSYCL::CudaBackend::K_PEER_ATOMICS ? 1 : 0;
        return answer_cuda("device_get_p2p_attribute");
    };
    api.enable_peer_access = [](void* peer, unsigned)
    {
        cuda_record().peer = peer;
        return answer_cuda("enable_peer_access");
    };
    api.disable_peer_access = [](void* peer)
    {
        cuda_record().peer = peer;
        return answer_cuda("disable_peer_access");
    };
}

/// @brief Writes down the sizes and the kernel object of a launch, given through @p extra.
inline void note_cuda_launch(const std::array<unsigned, 7>& launch, void** extra)
{
    CudaRecord& record = cuda_record();
    record.launch = launch;
    const auto* const bytes = static_cast<const std::byte*>(extra[1]);
    record.argument.assign(bytes, bytes + *static_cast<const std::size_t*>(extra[3]));
}

/// @brief Returns the counts and the sizes of the groups of @p launch and its local memory.
inline std::array<unsigned, 7> sizes_of(const SushiSYCL::CudaBackend::CudaKernelNode& launch)
{
    return {launch.counts[0], launch.counts[1], launch.counts[2],   launch.sizes[0],
            launch.sizes[1],  launch.sizes[2],  launch.shared_bytes};
}

/// @brief Fills in the functions that build, change and launch graphs.
inline void add_fake_graphs(SushiSYCL::CudaBackend::CudaApi& api)
{
    using namespace SushiSYCL::CudaBackend;
    static int handle = 0;
    api.graph_create = [](void** graph, unsigned)
    {
        *graph = &handle;
        return answer_cuda("graph_create");
    };
    api.graph_destroy = [](void*)
    {
        return answer_cuda("graph_destroy");
    };
    api.graph_add_empty_node = [](void** node, void*, void* const*, std::size_t count)
    {
        *node = &handle;
        cuda_record().earlier.push_back(count);
        return answer_cuda("graph_add_empty_node");
    };
    api.graph_add_kernel_node =
        [](void** node, void*, void* const*, std::size_t count, const CudaKernelNode* launch)
    {
        *node = &handle;
        cuda_record().earlier.push_back(count);
        note_cuda_launch(sizes_of(*launch), launch->extra);
        return answer_cuda("graph_add_kernel_node");
    };
    api.graph_add_memcpy_node =
        [](void** node, void*, void* const*, std::size_t count, const CudaCopyNode* copy, void*)
    {
        *node = &handle;
        cuda_record().earlier.push_back(count);
        cuda_record().copy = *copy;
        return answer_cuda("graph_add_memcpy_node");
    };
    api.graph_add_memset_node =
        [](void** node, void*, void* const*, std::size_t count, const CudaSetNode* set, void*)
    {
        *node = &handle;
        cuda_record().earlier.push_back(count);
        cuda_record().set = *set;
        return answer_cuda("graph_add_memset_node");
    };
    api.graph_instantiate = [](void** launch, void*, unsigned long long)
    {
        *launch = &handle;
        return answer_cuda("graph_instantiate");
    };
    api.graph_exec_kernel_node_set_params = [](void*, void*, const CudaKernelNode* launch)
    {
        note_cuda_launch(sizes_of(*launch), launch->extra);
        return answer_cuda("graph_exec_kernel_node_set_params");
    };
    api.graph_exec_memcpy_node_set_params = [](void*, void*, const CudaCopyNode* copy, void*)
    {
        cuda_record().copy = *copy;
        return answer_cuda("graph_exec_memcpy_node_set_params");
    };
    api.graph_exec_memset_node_set_params = [](void*, void*, const CudaSetNode* set, void*)
    {
        cuda_record().set = *set;
        return answer_cuda("graph_exec_memset_node_set_params");
    };
    api.graph_launch = [](void*, void*)
    {
        return answer_cuda("graph_launch");
    };
    api.graph_exec_destroy = [](void*)
    {
        return answer_cuda("graph_exec_destroy");
    };
}

/// @brief Clears the record and returns the functions that write to it.
inline std::shared_ptr<const SushiSYCL::CudaBackend::CudaApi> fake_cuda()
{
    using SushiSYCL::CudaBackend::CudaAddress;
    using SushiSYCL::CudaBackend::CudaRowCopy;
    static int handles = 0;
    cuda_record() = {};
    auto api = std::make_shared<SushiSYCL::CudaBackend::CudaApi>();
    api->init = [](unsigned)
    {
        return answer_cuda("init");
    };
    api->driver_get_version = [](int* version)
    {
        *version = 12060;
        return 0;
    };
    api->get_error_name = [](int, const char** name)
    {
        *name = "CUDA_ERROR_OF_THE_TEST";
        return 0;
    };
    api->get_error_string = [](int, const char** text)
    {
        *text = "words of the test";
        return 0;
    };
    api->device_get_count = [](int* count)
    {
        *count = cuda_record().device_count;
        return 0;
    };
    api->device_get = [](int* device, int ordinal)
    {
        *device = ordinal;
        return 0;
    };
    api->device_get_name = [](char* name, int size, int)
    {
        constexpr std::string_view K_NAME = "Test GPU";
        const std::size_t length = std::min(K_NAME.size(), static_cast<std::size_t>(size - 1));
        std::memcpy(name, K_NAME.data(), length);
        name[length] = '\0';
        return 0;
    };
    api->device_total_mem = [](std::size_t* bytes, int)
    {
        *bytes = std::size_t{1} << 30;
        return 0;
    };
    api->device_get_attribute = [](int* value, int attribute, int)
    {
        const auto found = cuda_record().attributes.find(attribute);
        *value = found == cuda_record().attributes.end() ? 0 : found->second;
        return 0;
    };
    api->device_get_uuid = [](std::array<std::uint8_t, 16>* uuid, int device)
    {
        uuid->fill(static_cast<std::uint8_t>(0xf0 + device));
        return answer_cuda("device_get_uuid");
    };
    api->device_get_pci_bus_id = [](char* text, int, int)
    {
        std::memcpy(text, "0000:0A:00.0", sizeof "0000:0A:00.0");
        return answer_cuda("device_get_pci_bus_id");
    };
    api->mem_get_info = [](std::size_t* free, std::size_t* total)
    {
        *free = cuda_record().free_bytes;
        *total = std::size_t{1} << 30;
        return answer_cuda("mem_get_info");
    };
    api->primary_context_retain = [](void** context, int)
    {
        *context = &handles;
        return answer_cuda("primary_context_retain");
    };
    api->primary_context_release = [](int)
    {
        return answer_cuda("primary_context_release");
    };
    api->context_get_current = [](void** context)
    {
        *context = cuda_record().current;
        return 0;
    };
    api->context_set_current = [](void* context)
    {
        cuda_record().current = context;
        return answer_cuda("context_set_current");
    };
    api->stream_create = [](void** stream, unsigned)
    {
        *stream = &handles;
        return answer_cuda("stream_create");
    };
    api->event_query = [](void*)
    {
        return answer_cuda("event_query");
    };
    api->mem_alloc = [](CudaAddress* address, std::size_t)
    {
        *address = 4096;
        return answer_cuda("mem_alloc");
    };
    api->mem_alloc_managed = [](CudaAddress* address, std::size_t, unsigned)
    {
        *address = 8192;
        return answer_cuda("mem_alloc_managed");
    };
    api->mem_free = [](CudaAddress)
    {
        return answer_cuda("mem_free");
    };
    api->mem_host_alloc = [](void** pointer, std::size_t, unsigned)
    {
        *pointer = &handles;
        return answer_cuda("mem_host_alloc");
    };
    api->mem_free_host = [](void*)
    {
        return answer_cuda("mem_free_host");
    };
    api->pointer_get_attribute = [](void* value, int, CudaAddress address)
    {
        const auto found = cuda_record().memory_types.find(address);
        if (found == cuda_record().memory_types.end())
        {
            return SushiSYCL::CudaBackend::K_ERROR_INVALID_VALUE;
        }
        *static_cast<unsigned*>(value) = found->second;
        return 0;
    };
    api->memcpy_2d_async = [](const CudaRowCopy* copy, void*)
    {
        cuda_record().rows = *copy;
        return answer_cuda("memcpy_2d_async");
    };
    api->memset_d8_async = [](CudaAddress, unsigned char, std::size_t, void*)
    {
        return answer_cuda("memset_d8_async");
    };
    api->memset_d16_async = [](CudaAddress, unsigned short, std::size_t, void*)
    {
        return answer_cuda("memset_d16_async");
    };
    api->memset_d32_async = [](CudaAddress, unsigned, std::size_t, void*)
    {
        return answer_cuda("memset_d32_async");
    };
    api->module_load_data_ex = [](void** module, const void*, unsigned, int*, void** values)
    {
        *module = &handles;
        constexpr std::string_view K_LOG = "line 1: a word ptxas does not know";
        std::memcpy(values[0], K_LOG.data(), K_LOG.size());
        return answer_cuda("module_load_data_ex");
    };
    api->launch_kernel = [](void*, unsigned count_x, unsigned count_y, unsigned count_z,
                            unsigned size_x, unsigned size_y, unsigned size_z,
                            unsigned shared_bytes, void*, void**, void** extra)
    {
        note_cuda_launch({count_x, count_y, count_z, size_x, size_y, size_z, shared_bytes}, extra);
        return answer_cuda("launch_kernel");
    };
    api->launch_cooperative_kernel = [](void*, unsigned count_x, unsigned count_y, unsigned count_z,
                                        unsigned size_x, unsigned size_y, unsigned size_z,
                                        unsigned shared_bytes, void*, void** parameters)
    {
        CudaRecord& record = cuda_record();
        record.launch = {count_x, count_y, count_z, size_x, size_y, size_z, shared_bytes};
        record.parameter = parameters[0];
        return answer_cuda("launch_cooperative_kernel");
    };
    api->func_get_attribute = [](int* value, int attribute, void*)
    {
        // Every kernel takes groups of 640 work-items that keep 16 bytes each.
        *value = attribute == 0 ? 640 : 16;
        return answer_cuda("func_get_attribute");
    };
    api->occupancy_max_active_blocks = [](int* count, void*, int block_size, std::size_t)
    {
        // A processor holds 256 work-items of any kernel.
        *count = 256 / block_size;
        return answer_cuda("occupancy_max_active_blocks");
    };
    api->func_get_param_info = [](void*, std::size_t, std::size_t* offset, std::size_t* size)
    {
        *offset = 0;
        *size = 24;
        return answer_cuda("func_get_param_info");
    };
    add_fake_sharing(*api);
    add_fake_graphs(*api);
    return api;
}
