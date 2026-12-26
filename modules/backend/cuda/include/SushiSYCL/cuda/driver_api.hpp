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

#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>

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
        ClockRate = 13,           /**< CU_DEVICE_ATTRIBUTE_CLOCK_RATE */
        ComputeUnits = 16,        /**< CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT */
        IsIntegrated = 18,        /**< CU_DEVICE_ATTRIBUTE_INTEGRATED */
        CorrectsErrors = 32,      /**< CU_DEVICE_ATTRIBUTE_ECC_ENABLED */
        MemoryClockRate = 36,     /**< CU_DEVICE_ATTRIBUTE_MEMORY_CLOCK_RATE */
        MemoryBusWidth = 37,      /**< CU_DEVICE_ATTRIBUTE_GLOBAL_MEMORY_BUS_WIDTH */
        CacheSize = 38,           /**< CU_DEVICE_ATTRIBUTE_L2_CACHE_SIZE */
        ArchitectureMajor = 75,   /**< CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MAJOR */
        ArchitectureMinor = 76,   /**< CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MINOR */
        HasManagedMemory = 83,    /**< CU_DEVICE_ATTRIBUTE_MANAGED_MEMORY */
        HasHostAtomics = 86,      /**< CU_DEVICE_ATTRIBUTE_HOST_NATIVE_ATOMIC_SUPPORTED */
        ReachesSystemMemory = 88, /**< CU_DEVICE_ATTRIBUTE_PAGEABLE_MEMORY_ACCESS */
        HasConcurrentAccess = 89, /**< CU_DEVICE_ATTRIBUTE_CONCURRENT_MANAGED_ACCESS */
        LaunchesTogether = 95,    /**< CU_DEVICE_ATTRIBUTE_COOPERATIVE_LAUNCH */
        LocalMemory = 97,         /**< ..._ATTRIBUTE_MAX_SHARED_MEMORY_PER_BLOCK_OPTIN */
        DriverLocalMemory = 111,  /**< ..._ATTRIBUTE_RESERVED_SHARED_MEMORY_PER_BLOCK */
        CountsForVulkan = 114,    /**< ..._ATTRIBUTE_TIMELINE_SEMAPHORE_INTEROP_SUPPORTED */
        HasMemoryPools = 115,     /**< CU_DEVICE_ATTRIBUTE_MEMORY_POOLS_SUPPORTED */
    };

    inline constexpr int K_ERROR_INVALID_VALUE = 1;      /**< CUDA_ERROR_INVALID_VALUE */
    inline constexpr int K_POINTER_MEMORY_TYPE = 2;      /**< CU_POINTER_ATTRIBUTE_MEMORY_TYPE */
    inline constexpr unsigned K_MEMORY_HOST = 1;         /**< CU_MEMORYTYPE_HOST */
    inline constexpr unsigned K_MEMORY_DEVICE = 2;       /**< CU_MEMORYTYPE_DEVICE */
    inline constexpr int K_JIT_ERROR_LOG = 5;            /**< CU_JIT_ERROR_LOG_BUFFER */
    inline constexpr int K_JIT_ERROR_LOG_SIZE = 6;       /**< CU_JIT_ERROR_LOG_BUFFER_SIZE_BYTES */
    /// @brief Is `CU_DEVICE_P2P_ATTRIBUTE_NATIVE_ATOMIC_SUPPORTED`.
    inline constexpr int K_PEER_ATOMICS = 3;
    /// @brief Is `CU_FUNC_ATTRIBUTE_MAX_DYNAMIC_SHARED_SIZE_BYTES`.
    inline constexpr int K_DYNAMIC_LOCAL_BYTES = 8;

    inline constexpr std::uintptr_t K_LAUNCH_END = 0;    /**< CU_LAUNCH_PARAM_END */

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

    /// @brief Names the types in which the functions of CUDA differ from those of HIP.
    struct CudaTypes
    {
            using Address = CudaAddress;       /**< Is a CUdeviceptr. */
            using Word = unsigned;             /**< Is a value of 32 bits. */
            using Peer = void*;                /**< Is a CUcontext. */
            using KernelNode = CudaKernelNode; /**< Is a CUDA_KERNEL_NODE_PARAMS. */
    };

    /// @brief Holds each function of the driver that is called; the first ones are those HIP has too.
    struct CudaApi : CudaInterface::DriverFunctions<CudaTypes>
    {
            NamedFunction<int(int* device, int ordinal)> device_get;
            NamedFunction<int(void** context, int device)> primary_context_retain;
            NamedFunction<int(int device)> primary_context_release;
            NamedFunction<int(void** context)> context_get_current;
            NamedFunction<int(void* context)> context_set_current;

            NamedFunction<int(void* value, int attribute, CudaAddress address)>
                pointer_get_attribute;
            NamedFunction<int(CudaAddress destination, CudaAddress source, std::size_t size,
                              void* stream)>
                memcpy_async;
            NamedFunction<int(const CudaRowCopy* copy, void* stream)> memcpy_2d_async;

            NamedFunction<int(void** module, const void* image, unsigned option_count, int* options,
                              void** values)>
                module_load_data_ex;
            NamedFunction<int(void* function, std::size_t index, std::size_t* offset,
                              std::size_t* size)>
                func_get_param_info; /**< Is empty before 12.4. */
            NamedFunction<int(void* function, int attribute, int value)> func_set_attribute;

            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count, const CudaCopyNode* copy, void* context)>
                graph_add_memcpy_node;
            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count, const CudaSetNode* set, void* context)>
                graph_add_memset_node;
            NamedFunction<int(void* launch, void* node, const CudaCopyNode* copy, void* context)>
                graph_exec_memcpy_node_set_params;
            NamedFunction<int(void* launch, void* node, const CudaSetNode* set, void* context)>
                graph_exec_memset_node_set_params;
    };
} // namespace SushiSYCL::CudaBackend
