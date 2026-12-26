/**************************************************************************/
/* compile_driver_api.cpp                                                 */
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
 * @file compile_driver_api.cpp
 * @brief Compares the declarations of Level Zero's interface with its header.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/driver_api.hpp>

#include <type_traits>

static_assert(std::is_standard_layout_v<SushiSYCL::LevelZeroBackend::DeviceProperties>);

#if __has_include(<level_zero/ze_api.h>)

#include <cstddef>
#include <string_view>

#include <SushiSYCL/level_zero/level_zero_status.hpp>
#include <level_zero/ze_api.h>

#include "backend/same_call.hpp"

using namespace SushiSYCL::LevelZeroBackend;

static_assert(static_cast<int>(StructureType::DriverProperties) ==
              int{ZE_STRUCTURE_TYPE_DRIVER_PROPERTIES});
static_assert(static_cast<int>(StructureType::DeviceProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_PROPERTIES_1_2});
static_assert(static_cast<int>(StructureType::DeviceComputeProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_COMPUTE_PROPERTIES});
static_assert(static_cast<int>(StructureType::DeviceModuleProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_MODULE_PROPERTIES});
static_assert(static_cast<int>(StructureType::QueueGroupProperties) ==
              int{ZE_STRUCTURE_TYPE_COMMAND_QUEUE_GROUP_PROPERTIES});
static_assert(static_cast<int>(StructureType::DeviceMemoryProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_MEMORY_PROPERTIES});
static_assert(static_cast<int>(StructureType::DeviceMemoryAccessProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_MEMORY_ACCESS_PROPERTIES});
static_assert(static_cast<int>(StructureType::DeviceCacheProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_CACHE_PROPERTIES});
static_assert(static_cast<int>(StructureType::ContextDescription) ==
              int{ZE_STRUCTURE_TYPE_CONTEXT_DESC});
static_assert(static_cast<int>(StructureType::QueueDescription) ==
              int{ZE_STRUCTURE_TYPE_COMMAND_QUEUE_DESC});
static_assert(static_cast<int>(StructureType::EventPoolDescription) ==
              int{ZE_STRUCTURE_TYPE_EVENT_POOL_DESC});
static_assert(static_cast<int>(StructureType::EventDescription) ==
              int{ZE_STRUCTURE_TYPE_EVENT_DESC});
static_assert(static_cast<int>(StructureType::DeviceMemoryDescription) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_MEM_ALLOC_DESC});
static_assert(static_cast<int>(StructureType::HostMemoryDescription) ==
              int{ZE_STRUCTURE_TYPE_HOST_MEM_ALLOC_DESC});
static_assert(static_cast<int>(StructureType::ModuleDescription) ==
              int{ZE_STRUCTURE_TYPE_MODULE_DESC});
static_assert(static_cast<int>(StructureType::KernelDescription) ==
              int{ZE_STRUCTURE_TYPE_KERNEL_DESC});
static_assert(static_cast<int>(StructureType::KernelProperties) ==
              int{ZE_STRUCTURE_TYPE_KERNEL_PROPERTIES});
static_assert(static_cast<int>(StructureType::KernelPreferredGroupSize) ==
              int{ZE_STRUCTURE_TYPE_KERNEL_PREFERRED_GROUP_SIZE_PROPERTIES});
static_assert(static_cast<int>(StructureType::KernelLargestGroup) ==
              int{ZE_STRUCTURE_TYPE_KERNEL_MAX_GROUP_SIZE_EXT_PROPERTIES});
static_assert(static_cast<int>(K_API_VERSION) == int{ZE_API_VERSION_1_7});
static_assert(static_cast<int>(K_INIT_GPU_ONLY) == int{ZE_INIT_FLAG_GPU_ONLY});
static_assert(static_cast<int>(K_DEVICE_GPU) == int{ZE_DEVICE_TYPE_GPU});
static_assert(static_cast<int>(K_DEVICE_INTEGRATED) == int{ZE_DEVICE_PROPERTY_FLAG_INTEGRATED});
static_assert(static_cast<int>(K_DEVICE_CORRECTS) == int{ZE_DEVICE_PROPERTY_FLAG_ECC});
static_assert(static_cast<int>(K_FLOAT_DIVIDES) == int{ZE_DEVICE_FP_FLAG_ROUNDED_DIVIDE_SQRT});
static_assert(static_cast<int>(K_MODULE_FP16) == int{ZE_DEVICE_MODULE_FLAG_FP16});
static_assert(static_cast<int>(K_MODULE_FP64) == int{ZE_DEVICE_MODULE_FLAG_FP64});
static_assert(static_cast<int>(K_MODULE_ATOMIC64) == int{ZE_DEVICE_MODULE_FLAG_INT64_ATOMICS});
static_assert(static_cast<int>(K_ACCESS_READ_WRITE) == int{ZE_MEMORY_ACCESS_CAP_FLAG_RW});
static_assert(static_cast<int>(K_ACCESS_TOGETHER) == int{ZE_MEMORY_ACCESS_CAP_FLAG_CONCURRENT});
static_assert(static_cast<int>(K_ACCESS_ATOMIC) ==
              int{ZE_MEMORY_ACCESS_CAP_FLAG_CONCURRENT_ATOMIC});
static_assert(static_cast<int>(K_GROUP_COMPUTES) ==
              int{ZE_COMMAND_QUEUE_GROUP_PROPERTY_FLAG_COMPUTE});
static_assert(static_cast<int>(K_GROUP_COOPERATES) ==
              int{ZE_COMMAND_QUEUE_GROUP_PROPERTY_FLAG_COOPERATIVE_KERNELS});
static_assert(static_cast<int>(K_QUEUE_IN_ORDER) == int{ZE_COMMAND_QUEUE_FLAG_IN_ORDER});
static_assert(static_cast<int>(K_QUEUE_ASYNCHRONOUS) == int{ZE_COMMAND_QUEUE_MODE_ASYNCHRONOUS});
static_assert(static_cast<int>(K_EVENT_HOST_VISIBLE) == int{ZE_EVENT_POOL_FLAG_HOST_VISIBLE});
static_assert(static_cast<int>(K_SCOPE_HOST) == int{ZE_EVENT_SCOPE_FLAG_HOST});
static_assert(static_cast<int>(K_FORMAT_SPIRV) == int{ZE_MODULE_FORMAT_IL_SPIRV});
static_assert(static_cast<int>(K_REACH_ALL_USM) ==
              (ZE_KERNEL_INDIRECT_ACCESS_FLAG_HOST | ZE_KERNEL_INDIRECT_ACCESS_FLAG_DEVICE |
               ZE_KERNEL_INDIRECT_ACCESS_FLAG_SHARED));
static_assert(static_cast<int>(K_NOT_READY) == int{ZE_RESULT_NOT_READY});

static_assert(static_cast<int>(StructureType::PciProperties) ==
              int{ZE_STRUCTURE_TYPE_PCI_EXT_PROPERTIES});
static_assert(static_cast<int>(StructureType::DeviceIpVersion) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_IP_VERSION_EXT});
static_assert(sizeof(DeviceIpVersion) == sizeof(ze_device_ip_version_ext_t));
static_assert(offsetof(DeviceIpVersion, version) ==
              offsetof(ze_device_ip_version_ext_t, ipVersion));
static_assert(sizeof(PciProperties) == sizeof(ze_pci_ext_properties_t));
static_assert(offsetof(PciProperties, domain) == offsetof(ze_pci_ext_properties_t, address));
static_assert(offsetof(PciProperties, generation) == offsetof(ze_pci_ext_properties_t, maxSpeed));

static_assert(sizeof(DriverProperties) == sizeof(ze_driver_properties_t));
static_assert(offsetof(DriverProperties, version) ==
              offsetof(ze_driver_properties_t, driverVersion));

static_assert(sizeof(DeviceProperties) == sizeof(ze_device_properties_t));
static_assert(offsetof(DeviceProperties, kind) == offsetof(ze_device_properties_t, type));
static_assert(offsetof(DeviceProperties, vendor_id) == offsetof(ze_device_properties_t, vendorId));
static_assert(offsetof(DeviceProperties, flags) == offsetof(ze_device_properties_t, flags));
static_assert(offsetof(DeviceProperties, allocation_bytes) ==
              offsetof(ze_device_properties_t, maxMemAllocSize));
static_assert(offsetof(DeviceProperties, subslice_units) ==
              offsetof(ze_device_properties_t, numEUsPerSubslice));
static_assert(offsetof(DeviceProperties, slice_subslices) ==
              offsetof(ze_device_properties_t, numSubslicesPerSlice));
static_assert(offsetof(DeviceProperties, slices) == offsetof(ze_device_properties_t, numSlices));
static_assert(offsetof(DeviceProperties, timer_frequency) ==
              offsetof(ze_device_properties_t, timerResolution));
static_assert(offsetof(DeviceProperties, timer_bits) ==
              offsetof(ze_device_properties_t, timestampValidBits));
static_assert(offsetof(DeviceProperties, name) == offsetof(ze_device_properties_t, name));

static_assert(sizeof(DeviceComputeProperties) == sizeof(ze_device_compute_properties_t));
static_assert(offsetof(DeviceComputeProperties, group_items) ==
              offsetof(ze_device_compute_properties_t, maxTotalGroupSize));
static_assert(offsetof(DeviceComputeProperties, group_sizes) ==
              offsetof(ze_device_compute_properties_t, maxGroupSizeX));
static_assert(offsetof(DeviceComputeProperties, group_counts) ==
              offsetof(ze_device_compute_properties_t, maxGroupCountX));
static_assert(offsetof(DeviceComputeProperties, local_memory_bytes) ==
              offsetof(ze_device_compute_properties_t, maxSharedLocalMemory));
static_assert(offsetof(DeviceComputeProperties, sub_group_size_count) ==
              offsetof(ze_device_compute_properties_t, numSubGroupSizes));
static_assert(offsetof(DeviceComputeProperties, sub_group_sizes) ==
              offsetof(ze_device_compute_properties_t, subGroupSizes));

static_assert(sizeof(DeviceModuleProperties) == sizeof(ze_device_module_properties_t));
static_assert(offsetof(DeviceModuleProperties, flags) ==
              offsetof(ze_device_module_properties_t, flags));
static_assert(offsetof(DeviceModuleProperties, argument_bytes) ==
              offsetof(ze_device_module_properties_t, maxArgumentsSize));

static_assert(sizeof(DeviceMemoryProperties) == sizeof(ze_device_memory_properties_t));
static_assert(offsetof(DeviceMemoryProperties, bytes) ==
              offsetof(ze_device_memory_properties_t, totalSize));

static_assert(sizeof(DeviceMemoryAccess) == sizeof(ze_device_memory_access_properties_t));
static_assert(offsetof(DeviceMemoryAccess, host) ==
              offsetof(ze_device_memory_access_properties_t, hostAllocCapabilities));
static_assert(offsetof(DeviceMemoryAccess, shared) ==
              offsetof(ze_device_memory_access_properties_t, sharedSingleDeviceAllocCapabilities));
static_assert(offsetof(DeviceMemoryAccess, system) ==
              offsetof(ze_device_memory_access_properties_t, sharedSystemAllocCapabilities));

static_assert(sizeof(DeviceCacheProperties) == sizeof(ze_device_cache_properties_t));
static_assert(offsetof(DeviceCacheProperties, bytes) ==
              offsetof(ze_device_cache_properties_t, cacheSize));

static_assert(sizeof(QueueGroupProperties) == sizeof(ze_command_queue_group_properties_t));
static_assert(offsetof(QueueGroupProperties, flags) ==
              offsetof(ze_command_queue_group_properties_t, flags));

static_assert(sizeof(ContextDescription) == sizeof(ze_context_desc_t));
static_assert(offsetof(ContextDescription, flags) == offsetof(ze_context_desc_t, flags));

static_assert(sizeof(QueueDescription) == sizeof(ze_command_queue_desc_t));
static_assert(offsetof(QueueDescription, ordinal) == offsetof(ze_command_queue_desc_t, ordinal));
static_assert(offsetof(QueueDescription, flags) == offsetof(ze_command_queue_desc_t, flags));
static_assert(offsetof(QueueDescription, mode) == offsetof(ze_command_queue_desc_t, mode));

static_assert(sizeof(EventPoolDescription) == sizeof(ze_event_pool_desc_t));
static_assert(offsetof(EventPoolDescription, flags) == offsetof(ze_event_pool_desc_t, flags));
static_assert(offsetof(EventPoolDescription, count) == offsetof(ze_event_pool_desc_t, count));

static_assert(sizeof(EventDescription) == sizeof(ze_event_desc_t));
static_assert(offsetof(EventDescription, index) == offsetof(ze_event_desc_t, index));
static_assert(offsetof(EventDescription, signal_scope) == offsetof(ze_event_desc_t, signal));

static_assert(sizeof(DeviceMemoryDescription) == sizeof(ze_device_mem_alloc_desc_t));
static_assert(offsetof(DeviceMemoryDescription, ordinal) ==
              offsetof(ze_device_mem_alloc_desc_t, ordinal));

static_assert(sizeof(HostMemoryDescription) == sizeof(ze_host_mem_alloc_desc_t));
static_assert(offsetof(HostMemoryDescription, flags) == offsetof(ze_host_mem_alloc_desc_t, flags));

static_assert(sizeof(ModuleDescription) == sizeof(ze_module_desc_t));
static_assert(offsetof(ModuleDescription, format) == offsetof(ze_module_desc_t, format));
static_assert(offsetof(ModuleDescription, size) == offsetof(ze_module_desc_t, inputSize));
static_assert(offsetof(ModuleDescription, code) == offsetof(ze_module_desc_t, pInputModule));
static_assert(offsetof(ModuleDescription, constants) == offsetof(ze_module_desc_t, pConstants));

static_assert(sizeof(KernelDescription) == sizeof(ze_kernel_desc_t));
static_assert(offsetof(KernelDescription, name) == offsetof(ze_kernel_desc_t, pKernelName));

static_assert(sizeof(KernelProperties) == sizeof(ze_kernel_properties_t));
static_assert(offsetof(KernelProperties, argument_count) ==
              offsetof(ze_kernel_properties_t, numKernelArgs));
static_assert(offsetof(KernelProperties, largest_sub_group) ==
              offsetof(ze_kernel_properties_t, maxSubgroupSize));
static_assert(offsetof(KernelProperties, private_bytes) ==
              offsetof(ze_kernel_properties_t, privateMemSize));

static_assert(sizeof(KernelPreferredGroupSize) ==
              sizeof(ze_kernel_preferred_group_size_properties_t));
static_assert(offsetof(KernelPreferredGroupSize, multiple) ==
              offsetof(ze_kernel_preferred_group_size_properties_t, preferredMultiple));
static_assert(sizeof(KernelLargestGroup) == sizeof(ze_kernel_max_group_size_properties_ext_t));
static_assert(offsetof(KernelLargestGroup, items) ==
              offsetof(ze_kernel_max_group_size_properties_ext_t, maxGroupSize));

static_assert(sizeof(CopyRegion) == sizeof(ze_copy_region_t));
static_assert(offsetof(CopyRegion, width) == offsetof(ze_copy_region_t, width));
static_assert(offsetof(CopyRegion, height) == offsetof(ze_copy_region_t, height));
static_assert(offsetof(CopyRegion, depth) == offsetof(ze_copy_region_t, depth));

static_assert(sizeof(GroupCount) == sizeof(ze_group_count_t));

static_assert(static_cast<int>(StructureType::ExternalMemoryProperties) ==
              int{ZE_STRUCTURE_TYPE_DEVICE_EXTERNAL_MEMORY_PROPERTIES});
static_assert(static_cast<int>(StructureType::MemoryFromFile) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMPORT_FD});
static_assert(static_cast<int>(StructureType::MemoryFromNtObject) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMPORT_WIN32});
static_assert(unsigned{ZE_EXTERNAL_MEMORY_TYPE_FLAG_OPAQUE_FD} == K_MEMORY_FD);
static_assert(unsigned{ZE_EXTERNAL_MEMORY_TYPE_FLAG_OPAQUE_WIN32} == K_MEMORY_WIN32);

static_assert(sizeof(ExtensionProperties) == sizeof(ze_driver_extension_properties_t));
static_assert(offsetof(ExtensionProperties, version) ==
              offsetof(ze_driver_extension_properties_t, version));

static_assert(sizeof(ExternalMemoryProperties) == sizeof(ze_device_external_memory_properties_t));
static_assert(offsetof(ExternalMemoryProperties, imports) ==
              offsetof(ze_device_external_memory_properties_t, memoryAllocationImportTypes));

static_assert(sizeof(MemoryFromFile) == sizeof(ze_external_memory_import_fd_t));
static_assert(offsetof(MemoryFromFile, kind) == offsetof(ze_external_memory_import_fd_t, flags));
static_assert(offsetof(MemoryFromFile, file_descriptor) ==
              offsetof(ze_external_memory_import_fd_t, fd));
static_assert(sizeof(MemoryFromNtObject) == sizeof(ze_external_memory_import_win32_handle_t));
static_assert(offsetof(MemoryFromNtObject, kind) ==
              offsetof(ze_external_memory_import_win32_handle_t, flags));
static_assert(offsetof(MemoryFromNtObject, handle) ==
              offsetof(ze_external_memory_import_win32_handle_t, handle));
static_assert(offsetof(MemoryFromNtObject, name) ==
              offsetof(ze_external_memory_import_win32_handle_t, name));

static_assert(SameCall<decltype(LevelZeroApi::init), decltype(&zeInit)>::value);
static_assert(SameCall<decltype(LevelZeroApi::driver_get), decltype(&zeDriverGet)>::value);
static_assert(SameCall<decltype(LevelZeroApi::driver_get_api_version),
                       decltype(&zeDriverGetApiVersion)>::value);
static_assert(SameCall<decltype(LevelZeroApi::driver_get_properties),
                       decltype(&zeDriverGetProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::driver_get_extensions),
                       decltype(&zeDriverGetExtensionProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get), decltype(&zeDeviceGet)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_properties),
                       decltype(&zeDeviceGetProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_pci_properties),
                       decltype(&zeDevicePciGetPropertiesExt)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_compute_properties),
                       decltype(&zeDeviceGetComputeProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_module_properties),
                       decltype(&zeDeviceGetModuleProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_memory_properties),
                       decltype(&zeDeviceGetMemoryProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_memory_access),
                       decltype(&zeDeviceGetMemoryAccessProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_cache_properties),
                       decltype(&zeDeviceGetCacheProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_queue_groups),
                       decltype(&zeDeviceGetCommandQueueGroupProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_get_external_memory),
                       decltype(&zeDeviceGetExternalMemoryProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::context_create), decltype(&zeContextCreate)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::context_destroy), decltype(&zeContextDestroy)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_create_immediate),
                       decltype(&zeCommandListCreateImmediate)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::list_destroy), decltype(&zeCommandListDestroy)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_synchronize),
                       decltype(&zeCommandListHostSynchronize)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_wait_on_events),
                       decltype(&zeCommandListAppendWaitOnEvents)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_signal_event),
                       decltype(&zeCommandListAppendSignalEvent)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_write_timestamp),
                       decltype(&zeCommandListAppendWriteGlobalTimestamp)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::list_copy), decltype(&zeCommandListAppendMemoryCopy)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_copy_region),
                       decltype(&zeCommandListAppendMemoryCopyRegion)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::list_fill), decltype(&zeCommandListAppendMemoryFill)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_launch),
                       decltype(&zeCommandListAppendLaunchKernel)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_launch_cooperative),
                       decltype(&zeCommandListAppendLaunchCooperativeKernel)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::event_pool_create), decltype(&zeEventPoolCreate)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::event_pool_destroy), decltype(&zeEventPoolDestroy)>::value);
static_assert(SameCall<decltype(LevelZeroApi::event_create), decltype(&zeEventCreate)>::value);
static_assert(SameCall<decltype(LevelZeroApi::event_destroy), decltype(&zeEventDestroy)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::event_synchronize), decltype(&zeEventHostSynchronize)>::value);
static_assert(SameCall<decltype(LevelZeroApi::event_query), decltype(&zeEventQueryStatus)>::value);
static_assert(SameCall<decltype(LevelZeroApi::event_reset), decltype(&zeEventHostReset)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::mem_alloc_device), decltype(&zeMemAllocDevice)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::mem_alloc_shared), decltype(&zeMemAllocShared)>::value);
static_assert(SameCall<decltype(LevelZeroApi::mem_alloc_host), decltype(&zeMemAllocHost)>::value);
static_assert(SameCall<decltype(LevelZeroApi::mem_free), decltype(&zeMemFree)>::value);
static_assert(SameCall<decltype(LevelZeroApi::module_create), decltype(&zeModuleCreate)>::value);
static_assert(SameCall<decltype(LevelZeroApi::module_destroy), decltype(&zeModuleDestroy)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::log_get_string), decltype(&zeModuleBuildLogGetString)>::value);
static_assert(
    SameCall<decltype(LevelZeroApi::log_destroy), decltype(&zeModuleBuildLogDestroy)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_create), decltype(&zeKernelCreate)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_destroy), decltype(&zeKernelDestroy)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_get_properties),
                       decltype(&zeKernelGetProperties)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_suggest_cooperative_groups),
                       decltype(&zeKernelSuggestMaxCooperativeGroupCount)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_set_group_size),
                       decltype(&zeKernelSetGroupSize)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_set_argument),
                       decltype(&zeKernelSetArgumentValue)>::value);
static_assert(SameCall<decltype(LevelZeroApi::kernel_set_indirect_access),
                       decltype(&zeKernelSetIndirectAccess)>::value);

// A header older than the extension has no semaphores to compare.
#if defined(ZE_EXTERNAL_SEMAPHORES_EXTENSION_NAME)

static_assert(std::string_view(ZE_EXTERNAL_SEMAPHORES_EXTENSION_NAME) == K_SEMAPHORE_EXTENSION);
static_assert(static_cast<int>(StructureType::SemaphoreDescription) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_EXT_DESC});
static_assert(static_cast<int>(StructureType::SemaphoreFromNtObject) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_WIN32_EXT_DESC});
static_assert(static_cast<int>(StructureType::SemaphoreFromFile) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_FD_EXT_DESC});
static_assert(static_cast<int>(StructureType::SemaphoreSignal) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_SIGNAL_PARAMS_EXT});
static_assert(static_cast<int>(StructureType::SemaphoreWait) ==
              int{ZE_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_WAIT_PARAMS_EXT});
static_assert(unsigned{ZE_EXTERNAL_SEMAPHORE_EXT_FLAG_OPAQUE_FD} == K_SEMAPHORE_FD);
static_assert(unsigned{ZE_EXTERNAL_SEMAPHORE_EXT_FLAG_OPAQUE_WIN32} == K_SEMAPHORE_WIN32);
static_assert(unsigned{ZE_EXTERNAL_SEMAPHORE_EXT_FLAG_VK_TIMELINE_SEMAPHORE_FD} == K_TIMELINE_FD);
static_assert(unsigned{ZE_EXTERNAL_SEMAPHORE_EXT_FLAG_VK_TIMELINE_SEMAPHORE_WIN32} ==
              K_TIMELINE_WIN32);

static_assert(sizeof(SemaphoreDescription) == sizeof(ze_external_semaphore_ext_desc_t));
static_assert(offsetof(SemaphoreDescription, kind) ==
              offsetof(ze_external_semaphore_ext_desc_t, flags));
static_assert(sizeof(SemaphoreFromNtObject) == sizeof(ze_external_semaphore_win32_ext_desc_t));
static_assert(offsetof(SemaphoreFromNtObject, handle) ==
              offsetof(ze_external_semaphore_win32_ext_desc_t, handle));
static_assert(offsetof(SemaphoreFromNtObject, name) ==
              offsetof(ze_external_semaphore_win32_ext_desc_t, name));
static_assert(sizeof(SemaphoreFromFile) == sizeof(ze_external_semaphore_fd_ext_desc_t));
static_assert(offsetof(SemaphoreFromFile, file_descriptor) ==
              offsetof(ze_external_semaphore_fd_ext_desc_t, fd));
static_assert(sizeof(SemaphoreValue) == sizeof(ze_external_semaphore_wait_params_ext_t));
static_assert(offsetof(SemaphoreValue, value) ==
              offsetof(ze_external_semaphore_wait_params_ext_t, value));
static_assert(sizeof(SemaphoreValue) == sizeof(ze_external_semaphore_signal_params_ext_t));
static_assert(offsetof(SemaphoreValue, value) ==
              offsetof(ze_external_semaphore_signal_params_ext_t, value));

static_assert(SameCall<decltype(LevelZeroApi::device_import_semaphore),
                       decltype(&zeDeviceImportExternalSemaphoreExt)>::value);
static_assert(SameCall<decltype(LevelZeroApi::device_release_semaphore),
                       decltype(&zeDeviceReleaseExternalSemaphoreExt)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_signal_semaphore),
                       decltype(&zeCommandListAppendSignalExternalSemaphoreExt)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_wait_semaphore),
                       decltype(&zeCommandListAppendWaitExternalSemaphoreExt)>::value);

static_assert(static_cast<int>(StructureType::ListDescription) ==
              int{ZE_STRUCTURE_TYPE_COMMAND_LIST_DESC});
static_assert(static_cast<int>(K_LIST_IN_ORDER) == int{ZE_COMMAND_LIST_FLAG_IN_ORDER});
static_assert(std::string_view(ZE_IMMEDIATE_COMMAND_LIST_APPEND_EXP_NAME) ==
              K_LIST_APPEND_EXTENSION);
static_assert(sizeof(ListDescription) == sizeof(ze_command_list_desc_t));
static_assert(offsetof(ListDescription, ordinal) ==
              offsetof(ze_command_list_desc_t, commandQueueGroupOrdinal));
static_assert(offsetof(ListDescription, flags) == offsetof(ze_command_list_desc_t, flags));
static_assert(SameCall<decltype(LevelZeroApi::list_create), decltype(&zeCommandListCreate)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_close), decltype(&zeCommandListClose)>::value);
static_assert(SameCall<decltype(LevelZeroApi::list_append_lists),
                       decltype(&zeCommandListImmediateAppendCommandListsExp)>::value);

#endif

#endif
