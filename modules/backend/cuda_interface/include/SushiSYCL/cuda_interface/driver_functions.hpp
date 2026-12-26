/**************************************************************************/
/* driver_functions.hpp                                                   */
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
 * @file driver_functions.hpp
 * @brief Declares the functions that the drivers of CUDA and HIP both have.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/cuda_interface/external_descriptions.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Names a property of a kernel.
    enum class FunctionAttribute : int
    {
        GroupItems = 0,   /**< ..._FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK */
        LocalBytes = 1,   /**< ..._FUNC_ATTRIBUTE_SHARED_SIZE_BYTES */
        PrivateBytes = 3, /**< ..._FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES */
    };

    inline constexpr unsigned K_STREAM_NON_BLOCKING = 1; /**< CU_STREAM_NON_BLOCKING */
    inline constexpr unsigned K_EVENT_TIMED = 0;         /**< CU_EVENT_DEFAULT */
    inline constexpr unsigned K_EVENT_UNTIMED = 2;       /**< CU_EVENT_DISABLE_TIMING */
    inline constexpr unsigned K_HOST_PORTABLE = 1;       /**< CU_MEMHOSTALLOC_PORTABLE */
    inline constexpr unsigned K_ATTACH_GLOBAL = 1;       /**< CU_MEM_ATTACH_GLOBAL */
    inline constexpr std::uintptr_t K_LAUNCH_BUFFER = 1; /**< CU_LAUNCH_PARAM_BUFFER_POINTER */
    inline constexpr std::uintptr_t K_LAUNCH_SIZE = 2;   /**< CU_LAUNCH_PARAM_BUFFER_SIZE */

    /**
     * @brief Holds the functions whose parameters differ in a type at most; each returns the number
     *        of an error, or 0.
     *
     * @tparam Types Names an `Address` of the driver, the `Word` of a set in 32 bits, what names a
     *         `Peer`, and the `KernelNode` of a graph.
     */
    template <typename Types>
    struct DriverFunctions
    {
            using Address = typename Types::Address;       /**< Is where memory starts. */
            using Word = typename Types::Word;             /**< Is a value of 32 bits. */
            using Peer = typename Types::Peer;             /**< Names another device. */
            using KernelNode = typename Types::KernelNode; /**< Holds the launch of a node. */

            NamedFunction<int(unsigned flags)> init;
            NamedFunction<int(int* version)> get_version;
            NamedFunction<int(int error, const char** name)> get_error_name;
            NamedFunction<int(int error, const char** text)> get_error_string;
            NamedFunction<int(int* count)> device_get_count;
            NamedFunction<int(char* name, int size, int device)> device_get_name;
            NamedFunction<int(std::size_t* bytes, int device)> device_total_mem;
            NamedFunction<int(int* value, int attribute, int device)> device_get_attribute;
            NamedFunction<int(std::array<std::uint8_t, 16>* uuid, int device)> device_get_uuid;
            NamedFunction<int(char* text, int size, int device)> device_get_pci_bus_id;

            NamedFunction<int(void** stream, unsigned flags)> stream_create;
            NamedFunction<int(void* stream)> stream_destroy;
            NamedFunction<int(void* stream)> stream_synchronize;
            NamedFunction<int(void* stream, void* event, unsigned flags)> stream_wait_event;

            NamedFunction<int(void** event, unsigned flags)> event_create;
            NamedFunction<int(void* event)> event_destroy;
            NamedFunction<int(void* event, void* stream)> event_record;
            NamedFunction<int(void* event)> event_query;
            NamedFunction<int(void* event)> event_synchronize;
            NamedFunction<int(float* milliseconds, void* start, void* end)> event_elapsed_time;

            NamedFunction<int(std::size_t* free, std::size_t* total)> mem_get_info;
            NamedFunction<int(Address* address, std::size_t size)> mem_alloc;
            NamedFunction<int(Address* address, std::size_t size, unsigned flags)>
                mem_alloc_managed;
            NamedFunction<int(Address address)> mem_free;
            NamedFunction<int(void** pointer, std::size_t size, unsigned flags)> mem_host_alloc;
            NamedFunction<int(void* pointer)> mem_free_host;
            NamedFunction<int(Address* address, std::size_t size, void* stream)> mem_alloc_async;
            NamedFunction<int(Address address, void* stream)> mem_free_async;
            NamedFunction<int(Address destination, unsigned char value, std::size_t count,
                              void* stream)>
                memset_d8_async;
            NamedFunction<int(Address destination, unsigned short value, std::size_t count,
                              void* stream)>
                memset_d16_async;
            NamedFunction<int(Address destination, Word value, std::size_t count, void* stream)>
                memset_d32_async;

            NamedFunction<int(void* module)> module_unload;
            NamedFunction<int(void** function, void* module, const char* name)>
                module_get_function;
            NamedFunction<int(int* value, int attribute, void* function)> func_get_attribute;
            NamedFunction<int(void* function, unsigned count_x, unsigned count_y, unsigned count_z,
                              unsigned size_x, unsigned size_y, unsigned size_z,
                              unsigned shared_bytes, void* stream, void** parameters,
                              void** extra)>
                launch_kernel;
            NamedFunction<int(void* function, unsigned count_x, unsigned count_y, unsigned count_z,
                              unsigned size_x, unsigned size_y, unsigned size_z,
                              unsigned shared_bytes, void* stream, void** parameters)>
                launch_cooperative_kernel;
            NamedFunction<int(int* count, void* function, int block_size, std::size_t shared_bytes)>
                occupancy_max_active_blocks;

            NamedFunction<int(void** memory, const MemoryHandleDescription* description)>
                import_external_memory;
            NamedFunction<int(Address* address, void* memory,
                              const MemoryPartDescription* description)>
                external_memory_get_mapped_buffer;
            NamedFunction<int(void* memory)> destroy_external_memory;
            NamedFunction<int(void** semaphore, const SemaphoreHandleDescription* description)>
                import_external_semaphore;
            NamedFunction<int(void* const* semaphores, const SemaphoreUse* uses, unsigned count,
                              void* stream)>
                wait_external_semaphores;
            NamedFunction<int(void* const* semaphores, const SemaphoreUse* uses, unsigned count,
                              void* stream)>
                signal_external_semaphores;
            NamedFunction<int(void* semaphore)> destroy_external_semaphore;

            NamedFunction<int(int* answer, int device, int peer)> device_can_access_peer;
            NamedFunction<int(int* value, int attribute, int device, int peer)>
                device_get_p2p_attribute;
            NamedFunction<int(Peer peer, unsigned flags)> enable_peer_access;
            NamedFunction<int(Peer peer)> disable_peer_access;

            NamedFunction<int(void** graph, unsigned flags)> graph_create;
            NamedFunction<int(void* graph)> graph_destroy;
            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count)>
                graph_add_empty_node;
            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count, const KernelNode* launch)>
                graph_add_kernel_node;
            NamedFunction<int(void** launch, void* graph, unsigned long long flags)>
                graph_instantiate;
            NamedFunction<int(void* launch, void* node, const KernelNode* kernel)>
                graph_exec_kernel_node_set_params;
            NamedFunction<int(void* launch, void* stream)> graph_launch;
            NamedFunction<int(void* launch)> graph_exec_destroy;
    };
} // namespace SushiSYCL::CudaInterface
