/**************************************************************************/
/* fake_driver.hpp                                                        */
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
 * @file fake_driver.hpp
 * @brief Declares a driver that records its calls, in what CUDA and HIP do alike.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/cuda_interface/external_descriptions.hpp>

/// @brief Holds what the fake driver was asked and what it answers.
/// @tparam Types Is what `DriverFunctions` takes.
template <typename Types>
struct FakeDriverRecord
{
        std::vector<std::string> calls;      /**< Lists the calls in order. */
        std::map<std::string, int> failures; /**< Names the calls that fail, and with what. */
        std::map<int, int> attributes;       /**< Answers for the devices, by number. */
        int device_count = 1;                /**< Counts the devices. */
        std::size_t free_bytes = 0;          /**< Is the free memory of each. */
        unsigned event_flags = 0;            /**< Is what the last event was created with. */
        std::array<unsigned, 7> launch{};    /**< Holds the sizes of the last launch. */
        std::vector<std::byte> argument;     /**< Holds the bytes of its kernel object. */
        std::uintptr_t launch_end = 0;       /**< Is the word that ended its options. */
        const void* parameter = nullptr;     /**< Is where a cooperative launch has its object. */
        SushiSYCL::CudaInterface::MemoryHandleDescription memory;       /**< Is the last import. */
        SushiSYCL::CudaInterface::SemaphoreHandleDescription semaphore; /**< Is the last import. */
        SushiSYCL::CudaInterface::SemaphoreUse use; /**< Is the last wait or signal. */
        std::array<std::byte, 64> shared{};         /**< Is memory of another interface. */
        bool reaches_peers = true;                  /**< Says memory of peers can be opened. */
        int peer_atomics = 0;                       /**< Is the one attribute a link has. */
        typename Types::Peer peer{};                /**< Is the last peer opened or closed. */
        std::vector<std::size_t> earlier; /**< Counts what each node of a graph waits for. */

        /// @brief Writes @p call down and returns how it ends.
        int answer(const char* call)
        {
            calls.emplace_back(call);
            const auto failure = failures.find(call);
            return failure == failures.end() ? 0 : failure->second;
        }

        /// @brief Counts how often @p call was made.
        [[nodiscard]] std::size_t calls_of(std::string_view call) const
        {
            return static_cast<std::size_t>(std::ranges::count(calls, call));
        }

        /// @brief Writes down the sizes and the kernel object of a launch, given through @p extra.
        void note_launch(const std::array<unsigned, 7>& sizes, void** extra)
        {
            launch = sizes;
            const auto* const bytes = static_cast<const std::byte*>(extra[1]);
            argument.assign(bytes, bytes + *static_cast<const std::size_t*>(extra[3]));
            launch_end = reinterpret_cast<std::uintptr_t>(extra[4]);
        }

        /// @brief Writes down the launch of the node @p node.
        void note_node(const typename Types::KernelNode& node)
        {
            note_launch({node.counts[0], node.counts[1], node.counts[2], node.sizes[0],
                         node.sizes[1], node.sizes[2], node.shared_bytes},
                        node.extra);
        }
};

/// @brief Is what every handle of the fake driver points to.
inline int fake_handle = 0;

/// @brief Fills in what a driver tells about itself and its devices.
/// @tparam Record Returns the `FakeDriverRecord` the functions write to.
template <auto Record, typename Types>
void add_fake_answers(SushiSYCL::CudaInterface::DriverFunctions<Types>& api)
{
    api.init = [](unsigned)
    {
        return Record().answer("init");
    };
    api.get_error_name = [](int, const char** name)
    {
        *name = "ERROR_OF_THE_TEST";
        return 0;
    };
    api.get_error_string = [](int, const char** text)
    {
        *text = "words of the test";
        return 0;
    };
    api.device_get_count = [](int* count)
    {
        *count = Record().device_count;
        return 0;
    };
    api.device_get_name = [](char* name, int, int)
    {
        std::memcpy(name, "Test GPU", sizeof "Test GPU");
        return 0;
    };
    api.device_total_mem = [](std::size_t* bytes, int)
    {
        *bytes = std::size_t{1} << 30;
        return 0;
    };
    api.device_get_attribute = [](int* value, int attribute, int)
    {
        const auto found = Record().attributes.find(attribute);
        *value = found == Record().attributes.end() ? 0 : found->second;
        return 0;
    };
    api.device_get_uuid = [](std::array<std::uint8_t, 16>* uuid, int device)
    {
        uuid->fill(static_cast<std::uint8_t>(0xa0 + device));
        return Record().answer("device_get_uuid");
    };
    api.device_get_pci_bus_id = [](char* text, int, int)
    {
        std::memcpy(text, "0000:0c:00.0", sizeof "0000:0c:00.0");
        return Record().answer("device_get_pci_bus_id");
    };
    api.mem_get_info = [](std::size_t* free, std::size_t* total)
    {
        *free = Record().free_bytes;
        *total = std::size_t{1} << 30;
        return Record().answer("mem_get_info");
    };
}

/// @brief Fills in the functions of streams, events and memory.
/// @tparam Record Returns the `FakeDriverRecord` the functions write to.
template <auto Record, typename Types>
void add_fake_commands(SushiSYCL::CudaInterface::DriverFunctions<Types>& api)
{
    using Address = typename Types::Address;
    using SushiSYCL::CudaInterface::address_of;
    api.stream_create = [](void** stream, unsigned)
    {
        *stream = &fake_handle;
        return Record().answer("stream_create");
    };
    api.event_create = [](void** event, unsigned flags)
    {
        *event = &fake_handle;
        Record().event_flags = flags;
        return Record().answer("event_create");
    };
    api.event_query = [](void*)
    {
        return Record().answer("event_query");
    };
    api.mem_alloc = [](Address* address, std::size_t)
    {
        *address = address_of<Address>(&fake_handle);
        return Record().answer("mem_alloc");
    };
    api.mem_alloc_managed = [](Address* address, std::size_t, unsigned)
    {
        *address = address_of<Address>(&fake_handle);
        return Record().answer("mem_alloc_managed");
    };
    api.mem_free = [](Address)
    {
        return Record().answer("mem_free");
    };
    api.mem_host_alloc = [](void** pointer, std::size_t, unsigned)
    {
        *pointer = &fake_handle;
        return Record().answer("mem_host_alloc");
    };
    api.mem_free_host = [](void*)
    {
        return Record().answer("mem_free_host");
    };
    api.mem_alloc_async = [](Address* address, std::size_t, void*)
    {
        *address = address_of<Address>(&fake_handle);
        return Record().answer("mem_alloc_async");
    };
    api.mem_free_async = [](Address, void*)
    {
        return Record().answer("mem_free_async");
    };
    api.memset_d8_async = [](Address, unsigned char, std::size_t, void*)
    {
        return Record().answer("memset_d8_async");
    };
    api.memset_d16_async = [](Address, unsigned short, std::size_t, void*)
    {
        return Record().answer("memset_d16_async");
    };
    api.memset_d32_async = [](Address, typename Types::Word, std::size_t, void*)
    {
        return Record().answer("memset_d32_async");
    };
}

/// @brief Fills in the functions that launch a kernel and tell about one.
/// @tparam Record Returns the `FakeDriverRecord` the functions write to.
template <auto Record, typename Types>
void add_fake_kernels(SushiSYCL::CudaInterface::DriverFunctions<Types>& api)
{
    api.launch_kernel = [](void*, unsigned count_x, unsigned count_y, unsigned count_z,
                           unsigned size_x, unsigned size_y, unsigned size_z, unsigned shared_bytes,
                           void*, void**, void** extra)
    {
        Record().note_launch({count_x, count_y, count_z, size_x, size_y, size_z, shared_bytes},
                             extra);
        return Record().answer("launch_kernel");
    };
    api.launch_cooperative_kernel =
        [](void*, unsigned count_x, unsigned count_y, unsigned count_z, unsigned size_x,
           unsigned size_y, unsigned size_z, unsigned shared_bytes, void*, void** parameters)
    {
        Record().launch = {count_x, count_y, count_z, size_x, size_y, size_z, shared_bytes};
        Record().parameter = parameters[0];
        return Record().answer("launch_cooperative_kernel");
    };
    api.module_get_function = [](void** function, void*, const char*)
    {
        *function = &fake_handle;
        return Record().answer("module_get_function");
    };
    api.func_get_attribute = [](int* value, int attribute, void*)
    {
        // Every kernel takes groups of 640 work-items that keep 16 bytes each.
        *value = attribute == 0 ? 640 : 16;
        return Record().answer("func_get_attribute");
    };
    api.occupancy_max_active_blocks = [](int* count, void*, int block_size, std::size_t)
    {
        // A processor holds 256 work-items of any kernel.
        *count = 256 / block_size;
        return Record().answer("occupancy_max_active_blocks");
    };
}

/// @brief Fills in the functions that share memory and semaphores and open peers.
/// @tparam Record Returns the `FakeDriverRecord` the functions write to.
template <auto Record, typename Types>
void add_fake_sharing(SushiSYCL::CudaInterface::DriverFunctions<Types>& api)
{
    using namespace SushiSYCL::CudaInterface;
    using Address = typename Types::Address;
    using Peer = typename Types::Peer;
    api.import_external_memory = [](void** memory, const MemoryHandleDescription* description)
    {
        Record().memory = *description;
        *memory = &fake_handle;
        return Record().answer("import_external_memory");
    };
    api.external_memory_get_mapped_buffer =
        [](Address* address, void*, const MemoryPartDescription* part)
    {
        *address = address_of<Address>(Record().shared.data() + part->offset);
        return Record().answer("external_memory_get_mapped_buffer");
    };
    api.destroy_external_memory = [](void*)
    {
        return Record().answer("destroy_external_memory");
    };
    api.import_external_semaphore =
        [](void** semaphore, const SemaphoreHandleDescription* description)
    {
        Record().semaphore = *description;
        *semaphore = &fake_handle;
        return Record().answer("import_external_semaphore");
    };
    api.wait_external_semaphores = [](void* const*, const SemaphoreUse* uses, unsigned count, void*)
    {
        Record().use = uses[count - 1];
        return Record().answer("wait_external_semaphores");
    };
    api.signal_external_semaphores =
        [](void* const*, const SemaphoreUse* uses, unsigned count, void*)
    {
        Record().use = uses[count - 1];
        return Record().answer("signal_external_semaphores");
    };
    api.destroy_external_semaphore = [](void*)
    {
        return Record().answer("destroy_external_semaphore");
    };
    api.device_can_access_peer = [](int* answer, int device, int peer)
    {
        *answer = Record().reaches_peers && device != peer ? 1 : 0;
        return Record().answer("device_can_access_peer");
    };
    api.device_get_p2p_attribute = [](int* value, int attribute, int, int)
    {
        *value = attribute == Record().peer_atomics ? 1 : 0;
        return Record().answer("device_get_p2p_attribute");
    };
    api.enable_peer_access = [](Peer peer, unsigned)
    {
        Record().peer = peer;
        return Record().answer("enable_peer_access");
    };
    api.disable_peer_access = [](Peer peer)
    {
        Record().peer = peer;
        return Record().answer("disable_peer_access");
    };
}

/// @brief Fills in the functions of graphs, but for the nodes that copy or set memory.
/// @tparam Record Returns the `FakeDriverRecord` the functions write to.
template <auto Record, typename Types>
void add_fake_graphs(SushiSYCL::CudaInterface::DriverFunctions<Types>& api)
{
    using KernelNode = typename Types::KernelNode;
    api.graph_create = [](void** graph, unsigned)
    {
        *graph = &fake_handle;
        return Record().answer("graph_create");
    };
    api.graph_destroy = [](void*)
    {
        return Record().answer("graph_destroy");
    };
    api.graph_add_empty_node = [](void** node, void*, void* const*, std::size_t count)
    {
        *node = &fake_handle;
        Record().earlier.push_back(count);
        return Record().answer("graph_add_empty_node");
    };
    api.graph_add_kernel_node =
        [](void** node, void*, void* const*, std::size_t count, const KernelNode* launch)
    {
        *node = &fake_handle;
        Record().earlier.push_back(count);
        Record().note_node(*launch);
        return Record().answer("graph_add_kernel_node");
    };
    api.graph_instantiate = [](void** launch, void*, unsigned long long)
    {
        *launch = &fake_handle;
        return Record().answer("graph_instantiate");
    };
    api.graph_exec_kernel_node_set_params = [](void*, void*, const KernelNode* launch)
    {
        Record().note_node(*launch);
        return Record().answer("graph_exec_kernel_node_set_params");
    };
    api.graph_launch = [](void*, void*)
    {
        return Record().answer("graph_launch");
    };
    api.graph_exec_destroy = [](void*)
    {
        return Record().answer("graph_exec_destroy");
    };
}

/// @brief Fills in every function that CUDA and HIP both have and the tests call, but for the
/// version, which each writes its own way.
/// @tparam Record Returns the `FakeDriverRecord` the functions write to.
template <auto Record, typename Types>
void add_fake_functions(SushiSYCL::CudaInterface::DriverFunctions<Types>& api)
{
    add_fake_answers<Record>(api);
    add_fake_commands<Record>(api);
    add_fake_kernels<Record>(api);
    add_fake_sharing<Record>(api);
    add_fake_graphs<Record>(api);
}
