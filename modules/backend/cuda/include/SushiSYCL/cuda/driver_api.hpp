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
 * @brief Declares the part of the CUDA Driver API 12.0 this backend calls.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/gpu_driver/external_descriptions.hpp>

namespace SushiSYCL::CudaBackend
{
    /// @brief Is an address of the driver.
    using CudaAddress = unsigned long long;

    /// @brief Is the version of the interface the functions are asked for in.
    inline constexpr int K_API_VERSION = 12000;

    /// @brief Is the version that brought `cuFuncGetParamInfo`, which an older driver lacks.
    inline constexpr int K_PARAM_INFO_VERSION = 12040;

    /// @brief Names a property of a device.
    enum class CudaAttribute : int
    {
        GroupItems = 1,           /**< CU_DEVICE_ATTRIBUTE_MAX_THREADS_PER_BLOCK */
        GroupSizeX = 2,           /**< CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_X */
        GroupSizeY = 3,           /**< CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_Y */
        GroupSizeZ = 4,           /**< CU_DEVICE_ATTRIBUTE_MAX_BLOCK_DIM_Z */
        GroupCountX = 5,          /**< CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_X */
        GroupCountY = 6,          /**< CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_Y */
        GroupCountZ = 7,          /**< CU_DEVICE_ATTRIBUTE_MAX_GRID_DIM_Z */
        LocalMemory = 8,          /**< CU_DEVICE_ATTRIBUTE_MAX_SHARED_MEMORY_PER_BLOCK */
        ComputeUnits = 16,        /**< CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT */
        IsIntegrated = 18,        /**< CU_DEVICE_ATTRIBUTE_INTEGRATED */
        CacheSize = 38,           /**< CU_DEVICE_ATTRIBUTE_L2_CACHE_SIZE */
        ArchitectureMajor = 75,   /**< CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MAJOR */
        ArchitectureMinor = 76,   /**< CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MINOR */
        HasManagedMemory = 83,    /**< CU_DEVICE_ATTRIBUTE_MANAGED_MEMORY */
        HasHostAtomics = 86,      /**< CU_DEVICE_ATTRIBUTE_HOST_NATIVE_ATOMIC_SUPPORTED */
        ReachesSystemMemory = 88, /**< CU_DEVICE_ATTRIBUTE_PAGEABLE_MEMORY_ACCESS */
        HasConcurrentAccess = 89, /**< CU_DEVICE_ATTRIBUTE_CONCURRENT_MANAGED_ACCESS */
        LaunchesTogether = 95,    /**< CU_DEVICE_ATTRIBUTE_COOPERATIVE_LAUNCH */
        CountsForVulkan = 114,    /**< ..._ATTRIBUTE_TIMELINE_SEMAPHORE_INTEROP_SUPPORTED */
        HasMemoryPools = 115,     /**< CU_DEVICE_ATTRIBUTE_MEMORY_POOLS_SUPPORTED */
    };

    /// @brief Names a property of a kernel.
    enum class CudaFunctionAttribute : int
    {
        GroupItems = 0,   /**< CU_FUNC_ATTRIBUTE_MAX_THREADS_PER_BLOCK */
        PrivateBytes = 3, /**< CU_FUNC_ATTRIBUTE_LOCAL_SIZE_BYTES */
    };

    inline constexpr int K_ERROR_INVALID_VALUE = 1;      /**< CUDA_ERROR_INVALID_VALUE */
    inline constexpr int K_ERROR_LAUNCH_TIMEOUT = 702;   /**< CUDA_ERROR_LAUNCH_TIMEOUT */
    inline constexpr unsigned K_STREAM_NON_BLOCKING = 1; /**< CU_STREAM_NON_BLOCKING */
    inline constexpr unsigned K_EVENT_TIMED = 0;         /**< CU_EVENT_DEFAULT */
    inline constexpr unsigned K_EVENT_UNTIMED = 2;       /**< CU_EVENT_DISABLE_TIMING */
    inline constexpr unsigned K_HOST_PORTABLE = 1;       /**< CU_MEMHOSTALLOC_PORTABLE */
    inline constexpr unsigned K_ATTACH_GLOBAL = 1;       /**< CU_MEM_ATTACH_GLOBAL */
    inline constexpr int K_POINTER_MEMORY_TYPE = 2;      /**< CU_POINTER_ATTRIBUTE_MEMORY_TYPE */
    inline constexpr unsigned K_MEMORY_HOST = 1;         /**< CU_MEMORYTYPE_HOST */
    inline constexpr unsigned K_MEMORY_DEVICE = 2;       /**< CU_MEMORYTYPE_DEVICE */
    inline constexpr int K_JIT_ERROR_LOG = 5;            /**< CU_JIT_ERROR_LOG_BUFFER */
    inline constexpr int K_JIT_ERROR_LOG_SIZE = 6;       /**< CU_JIT_ERROR_LOG_BUFFER_SIZE_BYTES */
    /// @brief Is `CU_DEVICE_P2P_ATTRIBUTE_NATIVE_ATOMIC_SUPPORTED`.
    inline constexpr int K_PEER_ATOMICS = 3;

    inline constexpr std::uintptr_t K_LAUNCH_END = 0;    /**< CU_LAUNCH_PARAM_END */
    inline constexpr std::uintptr_t K_LAUNCH_BUFFER = 1; /**< CU_LAUNCH_PARAM_BUFFER_POINTER */
    inline constexpr std::uintptr_t K_LAUNCH_SIZE = 2;   /**< CU_LAUNCH_PARAM_BUFFER_SIZE */

    /// @brief Holds a copy of rows, as `CUDA_MEMCPY2D_v2` lays it out.
    struct CudaRowCopy
    {
            std::size_t source_x = 0;           /**< srcXInBytes */
            std::size_t source_y = 0;           /**< srcY */
            unsigned source_type = 0;           /**< srcMemoryType */
            const void* source_host = nullptr;  /**< srcHost */
            CudaAddress source_device = 0;      /**< srcDevice */
            void* source_array = nullptr;       /**< srcArray */
            std::size_t source_pitch = 0;       /**< srcPitch */
            std::size_t destination_x = 0;      /**< dstXInBytes */
            std::size_t destination_y = 0;      /**< dstY */
            unsigned destination_type = 0;      /**< dstMemoryType */
            void* destination_host = nullptr;   /**< dstHost */
            CudaAddress destination_device = 0; /**< dstDevice */
            void* destination_array = nullptr;  /**< dstArray */
            std::size_t destination_pitch = 0;  /**< dstPitch */
            std::size_t width = 0;              /**< WidthInBytes */
            std::size_t height = 0;             /**< Height */
    };

    /// @brief Holds the launch of a node, as `CUDA_KERNEL_NODE_PARAMS_v2` lays it out.
    struct CudaKernelNode
    {
            void* function = nullptr;           /**< func */
            std::array<unsigned, 3> counts{};   /**< gridDimX, gridDimY, gridDimZ */
            std::array<unsigned, 3> sizes{};    /**< blockDimX, blockDimY, blockDimZ */
            unsigned shared_bytes = 0;          /**< sharedMemBytes */
            void** parameters = nullptr;        /**< kernelParams */
            void** extra = nullptr;             /**< extra */
            void* kernel_of_library = nullptr;  /**< kern */
            void* context_of_library = nullptr; /**< ctx */
    };

    /// @brief Holds one side of the copy of a node, as `CUDA_MEMCPY3D_v2` lays it out.
    struct CudaCopySide
    {
            std::size_t x = 0;          /**< srcXInBytes or dstXInBytes */
            std::size_t y = 0;          /**< srcY or dstY */
            std::size_t z = 0;          /**< srcZ or dstZ */
            std::size_t level = 0;      /**< srcLOD or dstLOD */
            unsigned type = 0;          /**< srcMemoryType or dstMemoryType */
            const void* host = nullptr; /**< srcHost or dstHost */
            CudaAddress device = 0;     /**< srcDevice or dstDevice */
            void* array = nullptr;      /**< srcArray or dstArray */
            void* reserved = nullptr;   /**< reserved0 or reserved1 */
            std::size_t pitch = 0;      /**< srcPitch or dstPitch */
            std::size_t height = 0;     /**< srcHeight or dstHeight */
    };

    /// @brief Holds the copy of a node, as `CUDA_MEMCPY3D_v2` lays it out.
    struct CudaCopyNode
    {
            CudaCopySide source;      /**< Is what is read. */
            CudaCopySide destination; /**< Is what is written. */
            std::size_t width = 0;    /**< WidthInBytes */
            std::size_t height = 1;   /**< Height */
            std::size_t depth = 1;    /**< Depth */
    };

    /// @brief Holds the set of a node, as `CUDA_MEMSET_NODE_PARAMS_v1` lays it out.
    struct CudaSetNode
    {
            CudaAddress destination = 0; /**< dst */
            std::size_t pitch = 0;       /**< pitch */
            unsigned value = 0;          /**< value */
            unsigned element_size = 1;   /**< elementSize */
            std::size_t width = 0;       /**< width */
            std::size_t height = 1;      /**< height */
    };

    /**
     * @brief Holds the address of each function of the driver that is called.
     *
     * A context, a stream, an event, a module and a function of the driver are opaque pointers
     * here. Every function returns the number of a `CUresult`.
     */
    struct CudaApi
    {
            int (*init)(unsigned flags) = nullptr;
            int (*driver_get_version)(int* version) = nullptr;
            int (*get_error_name)(int error, const char** name) = nullptr;
            int (*get_error_string)(int error, const char** text) = nullptr;
            int (*device_get_count)(int* count) = nullptr;
            int (*device_get)(int* device, int ordinal) = nullptr;
            int (*device_get_name)(char* name, int size, int device) = nullptr;
            int (*device_total_mem)(std::size_t* bytes, int device) = nullptr;
            int (*device_get_attribute)(int* value, int attribute, int device) = nullptr;
            int (*device_get_uuid)(std::array<std::uint8_t, 16>* uuid, int device) = nullptr;
            int (*device_get_pci_bus_id)(char* text, int size, int device) = nullptr;
            int (*primary_context_retain)(void** context, int device) = nullptr;
            int (*primary_context_release)(int device) = nullptr;
            int (*context_get_current)(void** context) = nullptr;
            int (*context_set_current)(void* context) = nullptr;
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
            int (*mem_alloc)(CudaAddress* address, std::size_t size) = nullptr;
            int (*mem_alloc_managed)(CudaAddress* address, std::size_t size,
                                     unsigned flags) = nullptr;
            int (*mem_free)(CudaAddress address) = nullptr;
            int (*mem_host_alloc)(void** pointer, std::size_t size, unsigned flags) = nullptr;
            int (*mem_free_host)(void* pointer) = nullptr;
            int (*mem_alloc_async)(CudaAddress* address, std::size_t size, void* stream) = nullptr;
            int (*mem_free_async)(CudaAddress address, void* stream) = nullptr;
            int (*pointer_get_attribute)(void* value, int attribute, CudaAddress address) = nullptr;
            int (*memcpy_async)(CudaAddress destination, CudaAddress source, std::size_t size,
                                void* stream) = nullptr;
            int (*memcpy_2d_async)(const CudaRowCopy* copy, void* stream) = nullptr;
            int (*memset_d8_async)(CudaAddress destination, unsigned char value, std::size_t count,
                                   void* stream) = nullptr;
            int (*memset_d16_async)(CudaAddress destination, unsigned short value,
                                    std::size_t count, void* stream) = nullptr;
            int (*memset_d32_async)(CudaAddress destination, unsigned value, std::size_t count,
                                    void* stream) = nullptr;
            int (*module_load_data_ex)(void** module, const void* image, unsigned option_count,
                                       int* options, void** values) = nullptr;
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
                CudaAddress* address, void* memory,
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
            int (*enable_peer_access)(void* context, unsigned flags) = nullptr;
            int (*disable_peer_access)(void* context) = nullptr;
            int (*graph_create)(void** graph, unsigned flags) = nullptr;
            int (*graph_destroy)(void* graph) = nullptr;
            int (*graph_add_empty_node)(void** node, void* graph, void* const* earlier,
                                        std::size_t earlier_count) = nullptr;
            int (*graph_add_kernel_node)(void** node, void* graph, void* const* earlier,
                                         std::size_t earlier_count,
                                         const CudaKernelNode* launch) = nullptr;
            int (*graph_add_memcpy_node)(void** node, void* graph, void* const* earlier,
                                         std::size_t earlier_count, const CudaCopyNode* copy,
                                         void* context) = nullptr;
            int (*graph_add_memset_node)(void** node, void* graph, void* const* earlier,
                                         std::size_t earlier_count, const CudaSetNode* set,
                                         void* context) = nullptr;
            int (*graph_instantiate)(void** launch, void* graph,
                                     unsigned long long flags) = nullptr;
            int (*graph_exec_kernel_node_set_params)(void* launch, void* node,
                                                     const CudaKernelNode* kernel) = nullptr;
            int (*graph_exec_memcpy_node_set_params)(void* launch, void* node,
                                                     const CudaCopyNode* copy,
                                                     void* context) = nullptr;
            int (*graph_exec_memset_node_set_params)(void* launch, void* node,
                                                     const CudaSetNode* set,
                                                     void* context) = nullptr;
            int (*graph_launch)(void* launch, void* stream) = nullptr;
            int (*graph_exec_destroy)(void* launch) = nullptr;
            int (*occupancy_max_active_blocks)(int* count, void* function, int block_size,
                                               std::size_t shared_bytes) = nullptr;
            int (*func_get_param_info)(void* function, std::size_t index, std::size_t* offset,
                                       std::size_t* size) = nullptr; /**< Is null before 12.4. */
    };
} // namespace SushiSYCL::CudaBackend
