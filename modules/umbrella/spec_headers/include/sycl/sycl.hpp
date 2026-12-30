/**************************************************************************/
/* sycl.hpp                                                               */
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
 * @file sycl.hpp
 * @brief Includes the whole SYCL interface.
 * @author Mustafa Garip
 * @see modules/umbrella/spec_headers/README.md
 */

#pragma once

// It defines the version of the specification, so it comes first.
#include <SushiSYCL/feature_macros/feature_macros.hpp>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_tags.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>
#include <SushiSYCL/access_modes/no_init.hpp>
#include <SushiSYCL/accessors/accessor.hpp>
#include <SushiSYCL/accessors/host_accessor.hpp>
#include <SushiSYCL/architectures/architecture_descriptor.hpp>
#include <SushiSYCL/architectures/if_architecture.hpp>
#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/atomics/atomic_fence.hpp>
#include <SushiSYCL/atomics/atomic_ref.hpp>
#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_order_traits.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/buffers/buffer.hpp>
#include <SushiSYCL/buffers/buffer_allocator.hpp>
#include <SushiSYCL/buffers/buffer_properties.hpp>
#include <SushiSYCL/device_copyable/is_device_copyable.hpp>
#include <SushiSYCL/device_math/complex_library.hpp>
#include <SushiSYCL/device_math/library_functions.hpp>
#include <SushiSYCL/device_math/microsoft_complex_library.hpp>
#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/devices/float_queries.hpp>
#include <SushiSYCL/devices/image_queries.hpp>
#include <SushiSYCL/devices/memory_queries.hpp>
#include <SushiSYCL/devices/partition_queries.hpp>
#include <SushiSYCL/devices/platform.hpp>
#include <SushiSYCL/devices/vector_queries.hpp>
#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/events/profiling_queries.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>
#include <SushiSYCL/forward_progress/forward_progress.hpp>
#include <SushiSYCL/forward_progress/kernel_queue_queries.hpp>
#include <SushiSYCL/forward_progress/use_root_sync.hpp>
#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/group_algorithms/group_barrier.hpp>
#include <SushiSYCL/group_algorithms/group_exchange.hpp>
#include <SushiSYCL/group_algorithms/group_predicates.hpp>
#include <SushiSYCL/group_algorithms/group_reductions.hpp>
#include <SushiSYCL/group_algorithms/is_group.hpp>
#include <SushiSYCL/group_algorithms/joint_predicates.hpp>
#include <SushiSYCL/group_algorithms/joint_reductions.hpp>
#include <SushiSYCL/group_algorithms/known_identity.hpp>
#include <SushiSYCL/imported_resources/resource_macros.hpp>
#include <SushiSYCL/index_space/device_event.hpp>
#include <SushiSYCL/index_space/group.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/item.hpp>
#include <SushiSYCL/index_space/nd_item.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/index_space/sub_group.hpp>
#include <SushiSYCL/intel_descriptors/intel_descriptors.hpp>
#include <SushiSYCL/kernel_bundles/built_in_kernels.hpp>
#include <SushiSYCL/kernel_bundles/find_kernel_bundle.hpp>
#include <SushiSYCL/kernel_properties/device_has.hpp>
#include <SushiSYCL/kernel_properties/embedded_properties.hpp>
#include <SushiSYCL/kernel_properties/sub_group_size.hpp>
#include <SushiSYCL/kernel_properties/work_group_size.hpp>
#include <SushiSYCL/math/common_functions.hpp>
#include <SushiSYCL/math/fast_functions.hpp>
#include <SushiSYCL/math/geometric_functions.hpp>
#include <SushiSYCL/math/integer_functions.hpp>
#include <SushiSYCL/math/math_functions.hpp>
#include <SushiSYCL/math/relational_functions.hpp>
#include <SushiSYCL/matrix/matrix_combinations.hpp>
#include <SushiSYCL/matrix/prefetch_hints.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/group_local_memory.hpp>
#include <SushiSYCL/memory_spaces/local_accessor.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/oneapi_graph/graph_macro.hpp>
#include <SushiSYCL/peer_memory/peer_members.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/property_lists/properties.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_properties.hpp>
#include <SushiSYCL/reduction/buffer_reduction.hpp>
#include <SushiSYCL/reduction/reduction.hpp>
#include <SushiSYCL/reduction/span_reduction.hpp>
#include <SushiSYCL/span/span.hpp>
#include <SushiSYCL/usm_allocation/alloc.hpp>
#include <SushiSYCL/usm_allocation/device_allocation.hpp>
#include <SushiSYCL/usm_allocation/host_allocation.hpp>
#include <SushiSYCL/usm_allocation/kind_allocation.hpp>
#include <SushiSYCL/usm_allocation/shared_allocation.hpp>
#include <SushiSYCL/usm_allocation/usm_allocator.hpp>
#include <SushiSYCL/usm_allocation/usm_pointers.hpp>
#include <SushiSYCL/vector_types/bit_cast.hpp>
#include <SushiSYCL/vector_types/byte.hpp>
#include <SushiSYCL/vector_types/elem.hpp>
#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/half_limits.hpp>
#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/marray_aliases.hpp>
#include <SushiSYCL/vector_types/rounding_mode.hpp>
#include <SushiSYCL/vector_types/vec.hpp>
#include <SushiSYCL/vector_types/vec_aliases.hpp>
