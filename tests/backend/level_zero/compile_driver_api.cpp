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

#include <SushiSYCL/level_zero/level_zero_status.hpp>
#include <level_zero/ze_api.h>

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

#endif
