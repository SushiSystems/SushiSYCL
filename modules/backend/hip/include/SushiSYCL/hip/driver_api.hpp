/**************************************************************************/
/* driver_api.hpp                                                         */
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
 * @file driver_api.hpp
 * @brief Declares the part of HIP 6 this backend calls.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/gpu_driver/external_descriptions.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Names a property of a device.
    enum class HipAttribute : int
    {
        HasConcurrentAccess = 9,  /**< hipDeviceAttributeConcurrentManagedAccess */
        LaunchesTogether = 10,    /**< hipDeviceAttributeCooperativeLaunch */
        HasHostAtomics = 15,      /**< hipDeviceAttributeHostNativeAtomicSupported */
        IsIntegrated = 16,        /**< hipDeviceAttributeIntegrated */
        CacheSize = 19,           /**< hipDeviceAttributeL2CacheSize */
        HasManagedMemory = 24,    /**< hipDeviceAttributeManagedMemory */
        GroupSizeX = 26,          /**< hipDeviceAttributeMaxBlockDimX */
        GroupSizeY = 27,          /**< hipDeviceAttributeMaxBlockDimY */
        GroupSizeZ = 28,          /**< hipDeviceAttributeMaxBlockDimZ */
        GroupItems = 56,          /**< hipDeviceAttributeMaxThreadsPerBlock */
        ComputeUnits = 63,        /**< hipDeviceAttributeMultiprocessorCount */
        ReachesSystemMemory = 65, /**< hipDeviceAttributePageableMemoryAccess */
        LocalMemory = 74,         /**< hipDeviceAttributeMaxSharedMemoryPerBlock */
        SubGroupSize = 87,        /**< hipDeviceAttributeWarpSize */
        HasMemoryPools = 88,      /**< hipDeviceAttributeMemoryPoolsSupported */
    };

    /// @brief Names a property of a kernel.
    enum class HipFunctionAttribute : int
    {
        GroupItems = 0,   /**< HIP_FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK */
        PrivateBytes = 3, /**< HIP_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES */
    };

    inline constexpr unsigned K_STREAM_NON_BLOCKING = 1; /**< hipStreamNonBlocking */
    inline constexpr unsigned K_EVENT_TIMED = 0;         /**< hipEventDefault */
    inline constexpr unsigned K_EVENT_UNTIMED = 2;       /**< hipEventDisableTiming */
    inline constexpr unsigned K_HOST_PORTABLE = 1;       /**< hipHostMallocPortable */
    inline constexpr unsigned K_ATTACH_GLOBAL = 1;       /**< hipMemAttachGlobal */
    inline constexpr int K_COPY_BY_ADDRESS = 4;          /**< hipMemcpyDefault */
    inline constexpr std::uintptr_t K_LAUNCH_BUFFER = 1; /**< HIP_LAUNCH_PARAM_BUFFER_POINTER */
    inline constexpr std::uintptr_t K_LAUNCH_SIZE = 2;   /**< HIP_LAUNCH_PARAM_BUFFER_SIZE */
    /// @brief Is `hipDevP2PAttrNativeAtomicSupported`.
    inline constexpr int K_PEER_ATOMICS = 2;

    inline constexpr std::uintptr_t K_LAUNCH_END = 3; /**< HIP_LAUNCH_PARAM_END */

    /// @brief Holds `hipDeviceProp_tR0600`, of which the name of the architecture is read.
    struct alignas(8) HipDeviceProperties
    {
            char before[1160];      /**< Holds the fields before `gcnArchName`. */
            char architecture[256]; /**< Holds `gcnArchName`, such as `gfx1036`. */
            char after[56];         /**< Holds the fields after it. */
    };

    /// @brief Holds the launch of a node, as `hipKernelNodeParams` lays it out.
    struct HipKernelNode
    {
            std::array<std::uint32_t, 3> sizes{};  /**< blockDim */
            void** extra = nullptr;                /**< extra */
            void* function = nullptr;              /**< func */
            std::array<std::uint32_t, 3> counts{}; /**< gridDim */
            void** parameters = nullptr;           /**< kernelParams */
            unsigned shared_bytes = 0;             /**< sharedMemBytes */
    };

    /// @brief Holds one side of the copy of a node, as `hipMemcpy3DParms` lays it out.
    struct HipCopySide
    {
            void* array = nullptr;                 /**< srcArray or dstArray */
            std::array<std::size_t, 3> position{}; /**< srcPos or dstPos */
            void* pointer = nullptr;               /**< srcPtr.ptr or dstPtr.ptr */
            std::size_t pitch = 0;                 /**< srcPtr.pitch or dstPtr.pitch */
            std::size_t width = 0;                 /**< srcPtr.xsize or dstPtr.xsize */
            std::size_t height = 0;                /**< srcPtr.ysize or dstPtr.ysize */
    };

    /// @brief Holds the copy of rows of a node, as `hipMemcpy3DParms` lays it out.
    struct HipCopyNode
    {
            HipCopySide source;                  /**< Is what is read. */
            HipCopySide destination;             /**< Is what is written. */
            std::array<std::size_t, 3> extent{}; /**< extent */
            int kind = K_COPY_BY_ADDRESS;        /**< kind */
    };

    /// @brief Holds the set of a node, as `hipMemsetParams` lays it out.
    struct HipSetNode
    {
            void* destination = nullptr; /**< dst */
            unsigned element_size = 1;   /**< elementSize */
            std::size_t height = 1;      /**< height */
            std::size_t pitch = 0;       /**< pitch */
            unsigned value = 0;          /**< value */
            std::size_t width = 0;       /**< width */
    };

    /**
     * @brief Holds the address of each function of HIP that is called.
     *
     * A stream, an event, a module and a function of HIP are opaque pointers here. Every function
     * returns the number of a `hipError_t`.
     */
    struct HipApi
    {
            int (*init)(unsigned flags) = nullptr;
            int (*runtime_get_version)(int* version) = nullptr;
            int (*get_error_name)(int error, const char** name) = nullptr;
            int (*get_error_string)(int error, const char** text) = nullptr;
            int (*get_device_count)(int* count) = nullptr;
            int (*device_get_name)(char* name, int size, int device) = nullptr;
            int (*device_total_mem)(std::size_t* bytes, int device) = nullptr;
            int (*device_get_attribute)(int* value, int attribute, int device) = nullptr;
            int (*device_get_uuid)(std::array<std::uint8_t, 16>* uuid, int device) = nullptr;
            int (*device_get_pci_bus_id)(char* text, int size, int device) = nullptr;
            int (*get_device_properties)(HipDeviceProperties* properties, int device) = nullptr;
            int (*get_device)(int* device) = nullptr;
            int (*set_device)(int device) = nullptr;
            int (*stream_create)(void** stream, unsigned flags) = nullptr;
            int (*stream_destroy)(void* stream) = nullptr;
            int (*stream_synchronize)(void* stream) = nullptr;
            int (*stream_wait_event)(void* stream, void* event, unsigned flags) = nullptr;
            int (*event_create)(void** event, unsigned flags) = nullptr;
            int (*event_destroy)(void* event) = nullptr;
            int (*event_record)(void* event, void* stream) = nullptr;
            int (*event_query)(void* event) = nullptr;
            int (*event_synchronize)(void* event) = nullptr;
            int (*event_elapsed_time)(float* milliseconds, void* start, void* end) = nullptr;
            int (*mem_get_info)(std::size_t* free, std::size_t* total) = nullptr;
            int (*malloc_device)(void** pointer, std::size_t size) = nullptr;
            int (*malloc_managed)(void** pointer, std::size_t size, unsigned flags) = nullptr;
            int (*free_device)(void* pointer) = nullptr;
            int (*host_malloc)(void** pointer, std::size_t size, unsigned flags) = nullptr;
            int (*host_free)(void* pointer) = nullptr;
            int (*malloc_async)(void** pointer, std::size_t size, void* stream) = nullptr;
            int (*free_async)(void* pointer, void* stream) = nullptr;
            int (*memcpy_async)(void* destination, const void* source, std::size_t size, int kind,
                                void* stream) = nullptr;
            int (*memcpy_2d_async)(void* destination, std::size_t destination_pitch,
                                   const void* source, std::size_t source_pitch, std::size_t width,
                                   std::size_t height, int kind, void* stream) = nullptr;
            int (*memset_d8_async)(void* destination, unsigned char value, std::size_t count,
                                   void* stream) = nullptr;
            int (*memset_d16_async)(void* destination, unsigned short value, std::size_t count,
                                    void* stream) = nullptr;
            int (*memset_d32_async)(void* destination, int value, std::size_t count,
                                    void* stream) = nullptr;
            int (*module_load_data)(void** module, const void* image) = nullptr;
            int (*module_unload)(void* module) = nullptr;
            int (*module_get_function)(void** function, void* module, const char* name) = nullptr;
            int (*func_get_attribute)(int* value, int attribute, void* function) = nullptr;
            int (*launch_kernel)(void* function, unsigned count_x, unsigned count_y,
                                 unsigned count_z, unsigned size_x, unsigned size_y,
                                 unsigned size_z, unsigned shared_bytes, void* stream,
                                 void** parameters, void** extra) = nullptr;
            int (*launch_cooperative_kernel)(void* function, unsigned count_x, unsigned count_y,
                                             unsigned count_z, unsigned size_x, unsigned size_y,
                                             unsigned size_z, unsigned shared_bytes, void* stream,
                                             void** parameters) = nullptr;
            int (*import_external_memory)(
                void** memory, const GpuBackend::MemoryHandleDescription* description) = nullptr;
            int (*external_memory_get_mapped_buffer)(
                void** address, void* memory,
                const GpuBackend::MemoryPartDescription* description) = nullptr;
            int (*destroy_external_memory)(void* memory) = nullptr;
            int (*import_external_semaphore)(
                void** semaphore,
                const GpuBackend::SemaphoreHandleDescription* description) = nullptr;
            int (*wait_external_semaphores)(void* const* semaphores,
                                            const GpuBackend::SemaphoreUse* uses, unsigned count,
                                            void* stream) = nullptr;
            int (*signal_external_semaphores)(void* const* semaphores,
                                              const GpuBackend::SemaphoreUse* uses, unsigned count,
                                              void* stream) = nullptr;
            int (*destroy_external_semaphore)(void* semaphore) = nullptr;
            int (*device_can_access_peer)(int* answer, int device, int peer) = nullptr;
            int (*device_get_p2p_attribute)(int* value, int attribute, int device,
                                            int peer) = nullptr;
            int (*enable_peer_access)(int peer, unsigned flags) = nullptr;
            int (*disable_peer_access)(int peer) = nullptr;
            int (*graph_create)(void** graph, unsigned flags) = nullptr;
            int (*graph_destroy)(void* graph) = nullptr;
            int (*graph_add_empty_node)(void** node, void* graph, void* const* earlier,
                                        std::size_t earlier_count) = nullptr;
            int (*graph_add_kernel_node)(void** node, void* graph, void* const* earlier,
                                         std::size_t earlier_count,
                                         const HipKernelNode* launch) = nullptr;
            int (*graph_add_memcpy_node_1d)(void** node, void* graph, void* const* earlier,
                                            std::size_t earlier_count, void* destination,
                                            const void* source, std::size_t size,
                                            int kind) = nullptr;
            int (*graph_add_memcpy_node)(void** node, void* graph, void* const* earlier,
                                         std::size_t earlier_count,
                                         const HipCopyNode* copy) = nullptr;
            int (*graph_add_memset_node)(void** node, void* graph, void* const* earlier,
                                         std::size_t earlier_count,
                                         const HipSetNode* set) = nullptr;
            int (*graph_instantiate)(void** launch, void* graph, void** error_node, char* log,
                                     std::size_t log_size) = nullptr;
            int (*graph_exec_kernel_node_set_params)(void* launch, void* node,
                                                     const HipKernelNode* kernel) = nullptr;
            int (*graph_exec_memcpy_node_set_params_1d)(void* launch, void* node, void* destination,
                                                        const void* source, std::size_t size,
                                                        int kind) = nullptr;
            int (*graph_exec_memset_node_set_params)(void* launch, void* node,
                                                     const HipSetNode* set) = nullptr;
            int (*graph_launch)(void* launch, void* stream) = nullptr;
            int (*graph_exec_destroy)(void* launch) = nullptr;
            int (*occupancy_max_active_blocks)(int* count, void* function, int block_size,
                                               std::size_t shared_bytes) = nullptr;
    };
} // namespace SushiSYCL::HipBackend
