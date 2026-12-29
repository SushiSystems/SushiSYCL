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

#include <SushiSYCL/cuda_interface/driver_functions.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Names a property of a device.
    enum class HipAttribute : int
    {
        CorrectsErrors = 0,       /**< hipDeviceAttributeEccEnabled */
        ClockRate = 5,            /**< hipDeviceAttributeClockRate */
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
        MemoryBusWidth = 59,      /**< hipDeviceAttributeMemoryBusWidth */
        MemoryClockRate = 60,     /**< hipDeviceAttributeMemoryClockRate */
        ComputeUnits = 63,        /**< hipDeviceAttributeMultiprocessorCount */
        ReachesSystemMemory = 65, /**< hipDeviceAttributePageableMemoryAccess */
        LocalMemory = 74,         /**< hipDeviceAttributeMaxSharedMemoryPerBlock */
        SubGroupSize = 87,        /**< hipDeviceAttributeWarpSize */
        HasMemoryPools = 88,      /**< hipDeviceAttributeMemoryPoolsSupported */
    };

    inline constexpr int K_COPY_BY_ADDRESS = 4;       /**< hipMemcpyDefault */
    inline constexpr unsigned K_WRITE_VALUE_DEFAULT = 0; /**< Writes the value as it is. */
    inline constexpr int K_PEER_ATOMICS = 2;          /**< hipDevP2PAttrNativeAtomicSupported */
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

    /// @brief Names the types in which the functions of HIP differ from those of CUDA.
    struct HipTypes
    {
            using Address = void*;            /**< Is a pointer to memory of any kind. */
            using Word = int;                 /**< Is a value of 32 bits. */
            using Peer = int;                 /**< Is the number of a device. */
            using KernelNode = HipKernelNode; /**< Is a hipKernelNodeParams. */
    };

    /// @brief Holds each function of HIP that is called; the first ones are those CUDA has too.
    struct HipApi : CudaInterface::DriverFunctions<HipTypes>
    {
            NamedFunction<int(HipDeviceProperties* properties, int device)> get_device_properties;
            NamedFunction<int(int* device)> get_device;
            NamedFunction<int(int device)> set_device;

            NamedFunction<int(void* destination, const void* source, std::size_t size, int kind,
                              void* stream)>
                memcpy_async;
            NamedFunction<int(void* destination, std::size_t destination_pitch, const void* source,
                              std::size_t source_pitch, std::size_t width, std::size_t height,
                              int kind, void* stream)>
                memcpy_2d_async;
            NamedFunction<int(void* stream, void* pointer, std::uint32_t value, unsigned flags)>
                stream_write_value_32;

            NamedFunction<int(void** module, const void* image)> module_load_data;

            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count, void* destination, const void* source,
                              std::size_t size, int kind)>
                graph_add_memcpy_node_1d;
            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count, const HipCopyNode* copy)>
                graph_add_memcpy_node;
            NamedFunction<int(void** node, void* graph, void* const* earlier,
                              std::size_t earlier_count, const HipSetNode* set)>
                graph_add_memset_node;
            NamedFunction<int(void* launch, void* node, void* destination, const void* source,
                              std::size_t size, int kind)>
                graph_exec_memcpy_node_set_params_1d;
            NamedFunction<int(void* launch, void* node, const HipSetNode* set)>
                graph_exec_memset_node_set_params;
    };
} // namespace SushiSYCL::HipBackend
