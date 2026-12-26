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
 * @brief Declares the part of Level Zero 1.7 this backend calls.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/dynamic_library/named_function.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Names what a structure given to the driver is.
    enum class StructureType : std::uint32_t
    {
        DeviceComputeProperties = 0x4,      /**< DEVICE_COMPUTE_PROPERTIES */
        DeviceModuleProperties = 0x5,       /**< DEVICE_MODULE_PROPERTIES */
        QueueGroupProperties = 0x6,         /**< COMMAND_QUEUE_GROUP_PROPERTIES */
        DeviceMemoryProperties = 0x7,       /**< DEVICE_MEMORY_PROPERTIES */
        DeviceMemoryAccessProperties = 0x8, /**< DEVICE_MEMORY_ACCESS_PROPERTIES */
        DeviceCacheProperties = 0x9,        /**< DEVICE_CACHE_PROPERTIES */
        DriverProperties = 0x1,             /**< DRIVER_PROPERTIES */
        ExternalMemoryProperties = 0xc,     /**< DEVICE_EXTERNAL_MEMORY_PROPERTIES */
        ContextDescription = 0xd,           /**< CONTEXT_DESC */
        QueueDescription = 0xe,             /**< COMMAND_QUEUE_DESC */
        ListDescription = 0xf,              /**< COMMAND_LIST_DESC */
        EventPoolDescription = 0x10,        /**< EVENT_POOL_DESC */
        EventDescription = 0x11,            /**< EVENT_DESC */
        DeviceMemoryDescription = 0x15,     /**< DEVICE_MEM_ALLOC_DESC */
        HostMemoryDescription = 0x16,       /**< HOST_MEM_ALLOC_DESC */
        MemoryFromFile = 0x19,              /**< EXTERNAL_MEMORY_IMPORT_FD */
        ModuleDescription = 0x1b,           /**< MODULE_DESC */
        KernelDescription = 0x1d,           /**< KERNEL_DESC */
        KernelProperties = 0x1e,            /**< KERNEL_PROPERTIES */
        KernelPreferredGroupSize = 0x21,    /**< KERNEL_PREFERRED_GROUP_SIZE_PROPERTIES */
        MemoryFromNtObject = 0x22,          /**< EXTERNAL_MEMORY_IMPORT_WIN32 */
        PciProperties = 0x10008,            /**< PCI_EXT_PROPERTIES */
        DeviceIpVersion = 0x1000f,          /**< DEVICE_IP_VERSION_EXT */
        KernelLargestGroup = 0x10013,       /**< KERNEL_MAX_GROUP_SIZE_EXT_PROPERTIES */
        DeviceProperties = 0x20006,         /**< DEVICE_PROPERTIES_1_2; the timer is in Hz. */
        SemaphoreDescription = 0x20022,     /**< EXTERNAL_SEMAPHORE_EXT_DESC */
        SemaphoreFromNtObject = 0x20023,    /**< EXTERNAL_SEMAPHORE_WIN32_EXT_DESC */
        SemaphoreFromFile = 0x20024,        /**< EXTERNAL_SEMAPHORE_FD_EXT_DESC */
        SemaphoreSignal = 0x20025,          /**< EXTERNAL_SEMAPHORE_SIGNAL_PARAMS_EXT */
        SemaphoreWait = 0x20026,            /**< EXTERNAL_SEMAPHORE_WAIT_PARAMS_EXT */
    };

    inline constexpr std::uint32_t K_API_VERSION = 0x10007; /**< ZE_API_VERSION_1_7 */
    inline constexpr std::uint32_t K_INIT_GPU_ONLY = 1;     /**< ZE_INIT_FLAG_GPU_ONLY */
    inline constexpr std::uint32_t K_DEVICE_GPU = 1;        /**< ZE_DEVICE_TYPE_GPU */
    inline constexpr std::uint32_t K_DEVICE_INTEGRATED = 1; /**< DEVICE_PROPERTY_FLAG_INTEGRATED */
    inline constexpr std::uint32_t K_DEVICE_CORRECTS = 4;   /**< DEVICE_PROPERTY_FLAG_ECC */
    inline constexpr std::uint32_t K_FLOAT_DIVIDES = 64;    /**< ..._FP_FLAG_ROUNDED_DIVIDE_SQRT */
    inline constexpr std::uint32_t K_MODULE_FP16 = 1;       /**< DEVICE_MODULE_FLAG_FP16 */
    inline constexpr std::uint32_t K_MODULE_FP64 = 2;       /**< DEVICE_MODULE_FLAG_FP64 */
    inline constexpr std::uint32_t K_MODULE_ATOMIC64 = 4;   /**< DEVICE_MODULE_FLAG_INT64_ATOMICS */
    inline constexpr std::uint32_t K_ACCESS_READ_WRITE = 1; /**< MEMORY_ACCESS_CAP_FLAG_RW */
    inline constexpr std::uint32_t K_ACCESS_TOGETHER = 4;   /**< ..._CAP_FLAG_CONCURRENT */
    inline constexpr std::uint32_t K_ACCESS_ATOMIC = 8;     /**< ..._CAP_FLAG_CONCURRENT_ATOMIC */
    inline constexpr std::uint32_t K_GROUP_COMPUTES = 1;    /**< ..._GROUP_PROPERTY_FLAG_COMPUTE */
    inline constexpr std::uint32_t K_GROUP_COOPERATES = 4;  /**< ..._FLAG_COOPERATIVE_KERNELS */
    inline constexpr std::uint32_t K_QUEUE_IN_ORDER = 2;    /**< COMMAND_QUEUE_FLAG_IN_ORDER */
    inline constexpr std::uint32_t K_LIST_IN_ORDER = 8;     /**< COMMAND_LIST_FLAG_IN_ORDER */
    inline constexpr std::uint32_t K_QUEUE_ASYNCHRONOUS = 2; /**< COMMAND_QUEUE_MODE_ASYNCHRONOUS */
    inline constexpr std::uint32_t K_EVENT_HOST_VISIBLE = 1; /**< EVENT_POOL_FLAG_HOST_VISIBLE */
    inline constexpr std::uint32_t K_SCOPE_HOST = 4;         /**< EVENT_SCOPE_FLAG_HOST */
    inline constexpr std::uint32_t K_FORMAT_SPIRV = 0;       /**< MODULE_FORMAT_IL_SPIRV */
    inline constexpr std::uint32_t K_REACH_ALL_USM = 7;      /**< KERNEL_INDIRECT_ACCESS_FLAG_* */
    inline constexpr std::uint32_t K_MEMORY_FD = 1;          /**< ..._MEMORY_TYPE_FLAG_OPAQUE_FD */
    inline constexpr std::uint32_t K_MEMORY_WIN32 = 4;    /**< ..._MEMORY_TYPE_FLAG_OPAQUE_WIN32 */
    inline constexpr std::uint32_t K_SEMAPHORE_FD = 1;    /**< ..._SEMAPHORE_EXT_FLAG_OPAQUE_FD */
    inline constexpr std::uint32_t K_SEMAPHORE_WIN32 = 2; /**< ..._EXT_FLAG_OPAQUE_WIN32 */
    inline constexpr std::uint32_t K_TIMELINE_FD = 0x80;  /**< ..._VK_TIMELINE_SEMAPHORE_FD */
    inline constexpr std::uint32_t K_TIMELINE_WIN32 = 0x100; /**< ..._VK_TIMELINE_..._WIN32 */
    inline constexpr const char* K_LIST_APPEND_EXTENSION =
        "ZE_experimental_immediate_command_list_append"; /**< ..._APPEND_EXP_NAME */
    inline constexpr const char* K_SEMAPHORE_EXTENSION =
        "ZE_extension_external_semaphores"; /**< ZE_EXTERNAL_SEMAPHORES_EXTENSION_NAME */
    inline constexpr std::uint64_t K_NO_TIME_LIMIT = ~std::uint64_t{0}; /**< UINT64_MAX */

    /// @brief Holds the version of a driver, as `ze_driver_properties_t` lays it out.
    struct DriverProperties
    {
            StructureType type = StructureType::DriverProperties; /**< stype */
            void* next = nullptr;                                 /**< pNext */
            std::array<std::uint8_t, 16> uuid{};                  /**< uuid */
            std::uint32_t version = 0;                            /**< driverVersion */
    };

    /// @brief Holds what a device is, as `ze_device_properties_t` lays it out.
    struct DeviceProperties
    {
            StructureType type = StructureType::DeviceProperties; /**< stype */
            void* next = nullptr;                                 /**< pNext */
            std::uint32_t kind = 0;                               /**< type */
            std::uint32_t vendor_id = 0;                          /**< vendorId */
            std::uint32_t device_id = 0;                          /**< deviceId */
            std::uint32_t flags = 0;                              /**< flags */
            std::uint32_t subdevice_id = 0;                       /**< subdeviceId */
            std::uint32_t clock_rate = 0;                         /**< coreClockRate */
            std::uint64_t allocation_bytes = 0;                   /**< maxMemAllocSize */
            std::uint32_t hardware_contexts = 0;                  /**< maxHardwareContexts */
            std::uint32_t queue_priority = 0;                     /**< maxCommandQueuePriority */
            std::uint32_t unit_threads = 0;                       /**< numThreadsPerEU */
            std::uint32_t unit_width = 0;                         /**< physicalEUSimdWidth */
            std::uint32_t subslice_units = 0;                     /**< numEUsPerSubslice */
            std::uint32_t slice_subslices = 0;                    /**< numSubslicesPerSlice */
            std::uint32_t slices = 0;                             /**< numSlices */
            std::uint64_t timer_frequency = 0;                    /**< timerResolution */
            std::uint32_t timer_bits = 0;                         /**< timestampValidBits */
            std::uint32_t kernel_timer_bits = 0;                  /**< kernelTimestampValidBits */
            std::array<std::uint8_t, 16> uuid{};                  /**< uuid */
            std::array<char, 256> name{};                         /**< name */
    };

    /// @brief Holds the version of the graphics, as `ze_device_ip_version_ext_t` lays it out; it
    /// hangs on a `DeviceProperties`.
    struct DeviceIpVersion
    {
            StructureType type = StructureType::DeviceIpVersion; /**< stype */
            const void* next = nullptr;                          /**< pNext */
            std::uint32_t version = 0;                           /**< ipVersion */
    };

    /// @brief Holds a place on the PCI bus, as `ze_pci_ext_properties_t` lays it out.
    struct PciProperties
    {
            StructureType type = StructureType::PciProperties; /**< stype */
            void* next = nullptr;                              /**< pNext */
            std::uint32_t domain = 0;                          /**< address.domain */
            std::uint32_t bus = 0;                             /**< address.bus */
            std::uint32_t device = 0;                          /**< address.device */
            std::uint32_t function = 0;                        /**< address.function */
            std::int32_t generation = 0;                       /**< maxSpeed.genVersion */
            std::int32_t lanes = 0;                            /**< maxSpeed.width */
            std::int64_t bandwidth = 0;                        /**< maxSpeed.maxBandwidth */
    };

    /// @brief Holds the limits of a launch, as `ze_device_compute_properties_t` lays them out.
    struct DeviceComputeProperties
    {
            StructureType type = StructureType::DeviceComputeProperties; /**< stype */
            void* next = nullptr;                                        /**< pNext */
            std::uint32_t group_items = 0;                               /**< maxTotalGroupSize */
            std::array<std::uint32_t, 3> group_sizes{};                  /**< maxGroupSizeX, Y, Z */
            std::array<std::uint32_t, 3> group_counts{};    /**< maxGroupCountX, Y, Z */
            std::uint32_t local_memory_bytes = 0;           /**< maxSharedLocalMemory */
            std::uint32_t sub_group_size_count = 0;         /**< numSubGroupSizes */
            std::array<std::uint32_t, 8> sub_group_sizes{}; /**< subGroupSizes */
    };

    /// @brief Holds what kernels may use, as `ze_device_module_properties_t` lays it out.
    struct DeviceModuleProperties
    {
            StructureType type = StructureType::DeviceModuleProperties; /**< stype */
            void* next = nullptr;                                       /**< pNext */
            std::uint32_t spirv_version = 0;              /**< spirvVersionSupported */
            std::uint32_t flags = 0;                      /**< flags */
            std::array<std::uint32_t, 3> float_flags{};   /**< fp16flags, fp32flags, fp64flags */
            std::uint32_t argument_bytes = 0;             /**< maxArgumentsSize */
            std::uint32_t print_bytes = 0;                /**< printfBufferSize */
            std::array<std::uint8_t, 16> native_kernel{}; /**< nativeKernelSupported */
    };

    /// @brief Holds one memory of a device, as `ze_device_memory_properties_t` lays it out.
    struct DeviceMemoryProperties
    {
            StructureType type = StructureType::DeviceMemoryProperties; /**< stype */
            void* next = nullptr;                                       /**< pNext */
            std::uint32_t flags = 0;                                    /**< flags */
            std::uint32_t clock_rate = 0;                               /**< maxClockRate */
            std::uint32_t bus_width = 0;                                /**< maxBusWidth */
            std::uint64_t bytes = 0;                                    /**< totalSize */
            std::array<char, 256> name{};                               /**< name */
    };

    /// @brief Says how a device reaches USM, as `ze_device_memory_access_properties_t` lays it out.
    struct DeviceMemoryAccess
    {
            StructureType type = StructureType::DeviceMemoryAccessProperties; /**< stype */
            void* next = nullptr;                                             /**< pNext */
            std::uint32_t host = 0;          /**< hostAllocCapabilities */
            std::uint32_t device = 0;        /**< deviceAllocCapabilities */
            std::uint32_t shared = 0;        /**< sharedSingleDeviceAllocCapabilities */
            std::uint32_t shared_across = 0; /**< sharedCrossDeviceAllocCapabilities */
            std::uint32_t system = 0;        /**< sharedSystemAllocCapabilities */
    };

    /// @brief Holds one cache of a device, as `ze_device_cache_properties_t` lays it out.
    struct DeviceCacheProperties
    {
            StructureType type = StructureType::DeviceCacheProperties; /**< stype */
            void* next = nullptr;                                      /**< pNext */
            std::uint32_t flags = 0;                                   /**< flags */
            std::size_t bytes = 0;                                     /**< cacheSize */
    };

    /// @brief Holds a kind of engine, as `ze_command_queue_group_properties_t` lays it out.
    struct QueueGroupProperties
    {
            StructureType type = StructureType::QueueGroupProperties; /**< stype */
            void* next = nullptr;                                     /**< pNext */
            std::uint32_t flags = 0;                                  /**< flags */
            std::size_t pattern_bytes = 0; /**< maxMemoryFillPatternSize */
            std::uint32_t queues = 0;      /**< numQueues */
    };

    /// @brief Describes a context, as `ze_context_desc_t` lays it out.
    struct ContextDescription
    {
            StructureType type = StructureType::ContextDescription; /**< stype */
            const void* next = nullptr;                             /**< pNext */
            std::uint32_t flags = 0;                                /**< flags */
    };

    /// @brief Describes a command list that is filled first and run later.
    struct ListDescription
    {
            StructureType type = StructureType::ListDescription; /**< stype */
            const void* next = nullptr;                          /**< pNext */
            std::uint32_t ordinal = 0;                           /**< commandQueueGroupOrdinal */
            std::uint32_t flags = 0;                             /**< flags */
    };

    /// @brief Describes a queue, as `ze_command_queue_desc_t` lays it out.
    struct QueueDescription
    {
            StructureType type = StructureType::QueueDescription; /**< stype */
            const void* next = nullptr;                           /**< pNext */
            std::uint32_t ordinal = 0;                            /**< ordinal */
            std::uint32_t index = 0;                              /**< index */
            std::uint32_t flags = 0;                              /**< flags */
            std::uint32_t mode = 0;                               /**< mode */
            std::uint32_t priority = 0;                           /**< priority */
    };

    /// @brief Describes a pool of events, as `ze_event_pool_desc_t` lays it out.
    struct EventPoolDescription
    {
            StructureType type = StructureType::EventPoolDescription; /**< stype */
            const void* next = nullptr;                               /**< pNext */
            std::uint32_t flags = 0;                                  /**< flags */
            std::uint32_t count = 0;                                  /**< count */
    };

    /// @brief Describes an event, as `ze_event_desc_t` lays it out.
    struct EventDescription
    {
            StructureType type = StructureType::EventDescription; /**< stype */
            const void* next = nullptr;                           /**< pNext */
            std::uint32_t index = 0;                              /**< index */
            std::uint32_t signal_scope = 0;                       /**< signal */
            std::uint32_t wait_scope = 0;                         /**< wait */
    };

    /// @brief Describes memory of a device, as `ze_device_mem_alloc_desc_t` lays it out.
    struct DeviceMemoryDescription
    {
            StructureType type = StructureType::DeviceMemoryDescription; /**< stype */
            const void* next = nullptr;                                  /**< pNext */
            std::uint32_t flags = 0;                                     /**< flags */
            std::uint32_t ordinal = 0;                                   /**< ordinal */
    };

    /// @brief Describes memory of the host, as `ze_host_mem_alloc_desc_t` lays it out.
    struct HostMemoryDescription
    {
            StructureType type = StructureType::HostMemoryDescription; /**< stype */
            const void* next = nullptr;                                /**< pNext */
            std::uint32_t flags = 0;                                   /**< flags */
    };

    /// @brief Describes code, as `ze_module_desc_t` lays it out.
    struct ModuleDescription
    {
            StructureType type = StructureType::ModuleDescription; /**< stype */
            const void* next = nullptr;                            /**< pNext */
            std::uint32_t format = K_FORMAT_SPIRV;                 /**< format */
            std::size_t size = 0;                                  /**< inputSize */
            const std::uint8_t* code = nullptr;                    /**< pInputModule */
            const char* build_flags = nullptr;                     /**< pBuildFlags */
            const void* constants = nullptr;                       /**< pConstants */
    };

    /// @brief Describes a kernel, as `ze_kernel_desc_t` lays it out.
    struct KernelDescription
    {
            StructureType type = StructureType::KernelDescription; /**< stype */
            const void* next = nullptr;                            /**< pNext */
            std::uint32_t flags = 0;                               /**< flags */
            const char* name = nullptr;                            /**< pKernelName */
    };

    /// @brief Holds what a kernel needs, as `ze_kernel_properties_t` lays it out.
    struct KernelProperties
    {
            StructureType type = StructureType::KernelProperties; /**< stype */
            void* next = nullptr;                                 /**< pNext */
            std::uint32_t argument_count = 0;                     /**< numKernelArgs */
            std::array<std::uint32_t, 3> group_sizes{};           /**< requiredGroupSizeX, Y, Z */
            std::uint32_t sub_group_count = 0;                    /**< requiredNumSubGroups */
            std::uint32_t sub_group_size = 0;                     /**< requiredSubgroupSize */
            std::uint32_t largest_sub_group = 0;                  /**< maxSubgroupSize */
            std::uint32_t most_sub_groups = 0;                    /**< maxNumSubgroups */
            std::uint32_t local_bytes = 0;                        /**< localMemSize */
            std::uint32_t private_bytes = 0;                      /**< privateMemSize */
            std::uint32_t spill_bytes = 0;                        /**< spillMemSize */
            std::array<std::uint8_t, 32> uuid{};                  /**< uuid */
    };

    /// @brief Holds `ze_kernel_preferred_group_size_properties_t`.
    struct KernelPreferredGroupSize
    {
            StructureType type = StructureType::KernelPreferredGroupSize; /**< stype */
            void* next = nullptr;                                         /**< pNext */
            std::uint32_t multiple = 0;                                   /**< preferredMultiple */
    };

    /// @brief Holds `ze_kernel_max_group_size_properties_ext_t`; a driver without the extension
    /// leaves the size as it is.
    struct KernelLargestGroup
    {
            StructureType type = StructureType::KernelLargestGroup; /**< stype */
            void* next = nullptr;                                   /**< pNext */
            std::uint32_t items = 0;                                /**< maxGroupSize */
    };

    /// @brief Holds the part of an array a copy touches, as `ze_copy_region_t` lays it out.
    struct CopyRegion
    {
            std::array<std::uint32_t, 3> origin{}; /**< originX, Y, Z */
            std::uint32_t width = 0;               /**< width */
            std::uint32_t height = 0;              /**< height */
            std::uint32_t depth = 0;               /**< depth */
    };

    /// @brief Names an extension of a driver, as `ze_driver_extension_properties_t` lays it out.
    struct ExtensionProperties
    {
            std::array<char, 256> name{}; /**< name */
            std::uint32_t version = 0;    /**< version */
    };

    /// @brief Says which shared memory a device takes and gives, as
    /// `ze_device_external_memory_properties_t` lays it out.
    struct ExternalMemoryProperties
    {
            StructureType type = StructureType::ExternalMemoryProperties; /**< stype */
            void* next = nullptr;                                         /**< pNext */
            std::uint32_t imports = 0;       /**< memoryAllocationImportTypes */
            std::uint32_t exports = 0;       /**< memoryAllocationExportTypes */
            std::uint32_t image_imports = 0; /**< imageImportTypes */
            std::uint32_t image_exports = 0; /**< imageExportTypes */
    };

    /// @brief Names memory of Linux to import, as `ze_external_memory_import_fd_t` lays it out; it
    /// hangs on a `DeviceMemoryDescription`, as the next one does.
    struct MemoryFromFile
    {
            StructureType type = StructureType::MemoryFromFile; /**< stype */
            const void* next = nullptr;                         /**< pNext */
            std::uint32_t kind = K_MEMORY_FD;                   /**< flags */
            int file_descriptor = -1;                           /**< fd */
    };

    /// @brief Names memory of Windows to import, as `ze_external_memory_import_win32_handle_t`.
    struct MemoryFromNtObject
    {
            StructureType type = StructureType::MemoryFromNtObject; /**< stype */
            const void* next = nullptr;                             /**< pNext */
            std::uint32_t kind = K_MEMORY_WIN32;                    /**< flags */
            void* handle = nullptr;                                 /**< handle */
            const void* name = nullptr;                             /**< name */
    };

    /// @brief Describes a semaphore, as `ze_external_semaphore_ext_desc_t` lays it out; one of the
    /// next two hangs on it.
    struct SemaphoreDescription
    {
            StructureType type = StructureType::SemaphoreDescription; /**< stype */
            const void* next = nullptr;                               /**< pNext */
            std::uint32_t kind = 0;                                   /**< flags */
    };

    /// @brief Names a semaphore of Windows, as `ze_external_semaphore_win32_ext_desc_t`.
    struct SemaphoreFromNtObject
    {
            StructureType type = StructureType::SemaphoreFromNtObject; /**< stype */
            const void* next = nullptr;                                /**< pNext */
            void* handle = nullptr;                                    /**< handle */
            const char* name = nullptr;                                /**< name */
    };

    /// @brief Names a semaphore of Linux, as `ze_external_semaphore_fd_ext_desc_t`.
    struct SemaphoreFromFile
    {
            StructureType type = StructureType::SemaphoreFromFile; /**< stype */
            const void* next = nullptr;                            /**< pNext */
            int file_descriptor = -1;                              /**< fd */
    };

    /// @brief Holds the value of a wait or a signal, as `ze_external_semaphore_wait_params_ext_t`
    /// and `ze_external_semaphore_signal_params_ext_t` lay it out.
    struct SemaphoreValue
    {
            StructureType type = StructureType::SemaphoreWait; /**< stype */
            const void* next = nullptr;                        /**< pNext */
            std::uint64_t value = 0;                           /**< value */
    };

    /// @brief Counts the groups of a launch, the fastest dimension first, as `ze_group_count_t`.
    using GroupCount = std::array<std::uint32_t, 3>;

    /**
     * @brief Holds each function of Level Zero that is called.
     *
     * A driver, a device, a context, a command list, an event, a module and a kernel are opaque
     * pointers here. Every function returns the number of a `ze_result_t`. The four that use an
     * external semaphore and `list_append_lists` are null with a loader older than their extension.
     */
    struct LevelZeroApi
    {
            NamedFunction<int(std::uint32_t flags)> init;
            NamedFunction<int(std::uint32_t* count, void** drivers)> driver_get;
            NamedFunction<int(void* driver, std::uint32_t* version)> driver_get_api_version;
            NamedFunction<int(void* driver, DriverProperties* properties)> driver_get_properties;
            NamedFunction<int(void* driver, std::uint32_t* count, ExtensionProperties* properties)>
                driver_get_extensions;
            NamedFunction<int(void* driver, std::uint32_t* count, void** devices)> device_get;
            NamedFunction<int(void* device, DeviceProperties* properties)> device_get_properties;
            NamedFunction<int(void* device, PciProperties* properties)> device_get_pci_properties;
            NamedFunction<int(void* device, DeviceComputeProperties* properties)>
                device_get_compute_properties;
            NamedFunction<int(void* device, DeviceModuleProperties* properties)>
                device_get_module_properties;
            NamedFunction<int(void* device, std::uint32_t* count,
                              DeviceMemoryProperties* properties)>
                device_get_memory_properties;
            NamedFunction<int(void* device, DeviceMemoryAccess* access)> device_get_memory_access;
            NamedFunction<int(void* device, std::uint32_t* count,
                              DeviceCacheProperties* properties)>
                device_get_cache_properties;
            NamedFunction<int(void* device, std::uint32_t* count, QueueGroupProperties* groups)>
                device_get_queue_groups;
            NamedFunction<int(void* device, ExternalMemoryProperties* properties)>
                device_get_external_memory;
            NamedFunction<int(void* device, const SemaphoreDescription* description,
                              void** semaphore)>
                device_import_semaphore;
            NamedFunction<int(void* semaphore)> device_release_semaphore;
            NamedFunction<int(void* driver, const ContextDescription* description, void** context)>
                context_create;
            NamedFunction<int(void* context)> context_destroy;
            NamedFunction<int(void* context, void* device, const QueueDescription* description,
                              void** list)>
                list_create_immediate;
            NamedFunction<int(void* context, void* device, const ListDescription* description,
                              void** list)>
                list_create;
            NamedFunction<int(void* list)> list_close;
            NamedFunction<int(void* list, std::uint32_t list_count, void** lists, void* signal,
                              std::uint32_t count, void** waits)>
                list_append_lists;
            NamedFunction<int(void* list)> list_destroy;
            NamedFunction<int(void* list, std::uint64_t nanoseconds)> list_synchronize;
            NamedFunction<int(void* list, std::uint32_t count, void** events)> list_wait_on_events;
            NamedFunction<int(void* list, void* event)> list_signal_event;
            NamedFunction<int(void* list, std::uint64_t* destination, void* signal,
                              std::uint32_t count, void** waits)>
                list_write_timestamp;
            NamedFunction<int(void* list, void* destination, const void* source, std::size_t size,
                              void* signal, std::uint32_t count, void** waits)>
                list_copy;
            NamedFunction<int(void* list, void* destination, const CopyRegion* destination_region,
                              std::uint32_t destination_pitch,
                              std::uint32_t destination_slice_pitch, const void* source,
                              const CopyRegion* source_region, std::uint32_t source_pitch,
                              std::uint32_t source_slice_pitch, void* signal, std::uint32_t count,
                              void** waits)>
                list_copy_region;
            NamedFunction<int(void* list, void* destination, const void* pattern,
                              std::size_t pattern_size, std::size_t size, void* signal,
                              std::uint32_t count, void** waits)>
                list_fill;
            NamedFunction<int(void* list, void* kernel, const GroupCount* groups, void* signal,
                              std::uint32_t count, void** waits)>
                list_launch;
            NamedFunction<int(void* list, void* kernel, const GroupCount* groups, void* signal,
                              std::uint32_t count, void** waits)>
                list_launch_cooperative;
            NamedFunction<int(void* list, std::uint32_t semaphore_count, void** semaphores,
                              SemaphoreValue* values, void* signal, std::uint32_t count,
                              void** waits)>
                list_signal_semaphore;
            NamedFunction<int(void* list, std::uint32_t semaphore_count, void** semaphores,
                              SemaphoreValue* values, void* signal, std::uint32_t count,
                              void** waits)>
                list_wait_semaphore;
            NamedFunction<int(void* context, const EventPoolDescription* description,
                              std::uint32_t device_count, void** devices, void** pool)>
                event_pool_create;
            NamedFunction<int(void* pool)> event_pool_destroy;
            NamedFunction<int(void* pool, const EventDescription* description, void** event)>
                event_create;
            NamedFunction<int(void* event)> event_destroy;
            NamedFunction<int(void* event, std::uint64_t nanoseconds)> event_synchronize;
            NamedFunction<int(void* event)> event_query;
            NamedFunction<int(void* event)> event_reset;
            NamedFunction<int(void* context, const DeviceMemoryDescription* description,
                              std::size_t size, std::size_t alignment, void* device,
                              void** pointer)>
                mem_alloc_device;
            NamedFunction<int(void* context, const DeviceMemoryDescription* on_device,
                              const HostMemoryDescription* on_host, std::size_t size,
                              std::size_t alignment, void* device, void** pointer)>
                mem_alloc_shared;
            NamedFunction<int(void* context, const HostMemoryDescription* description,
                              std::size_t size, std::size_t alignment, void** pointer)>
                mem_alloc_host;
            NamedFunction<int(void* context, void* pointer)> mem_free;
            NamedFunction<int(void* context, void* device, const ModuleDescription* description,
                              void** module, void** log)>
                module_create;
            NamedFunction<int(void* module)> module_destroy;
            NamedFunction<int(void* log, std::size_t* size, char* text)> log_get_string;
            NamedFunction<int(void* log)> log_destroy;
            NamedFunction<int(void* module, const KernelDescription* description, void** kernel)>
                kernel_create;
            NamedFunction<int(void* kernel)> kernel_destroy;
            NamedFunction<int(void* kernel, KernelProperties* properties)> kernel_get_properties;
            NamedFunction<int(void* kernel, std::uint32_t* count)>
                kernel_suggest_cooperative_groups;
            NamedFunction<int(void* kernel, std::uint32_t x, std::uint32_t y, std::uint32_t z)>
                kernel_set_group_size;
            NamedFunction<int(void* kernel, std::uint32_t index, std::size_t size,
                              const void* value)>
                kernel_set_argument;
            NamedFunction<int(void* kernel, std::uint32_t flags)> kernel_set_indirect_access;
    };
} // namespace SushiSYCL::LevelZeroBackend
