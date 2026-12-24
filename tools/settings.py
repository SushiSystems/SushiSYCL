# settings.py
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.
"""Holds the settings of one repository that the shared checkers read.

The settings run of the sushisystems-tooling skill adds a Sushi constant the file lacks and leaves
the others as they are. tools/tests/test_layering_table.py holds K_TIER_ORDER to the tier order of
cmake/SushiSYCLTiers.cmake.
"""

from __future__ import annotations

K_TIER_ORDER: tuple[str, ...] = (
    "foundation", "device", "runtime", "backend", "compiler", "direct", "api", "extension",
    "umbrella",
)
K_DOMAIN_TIERS: tuple[str, ...] = ()
K_SAME_TIER_EDGES: frozenset[tuple[str, str]] = frozenset({
    ("target_host", "target_contract"),
    ("gpu_builtins", "target_contract"),
    ("shuffle_groups", "target_contract"),
    ("target_nvptx", "gpu_builtins"),
    ("target_nvptx", "shuffle_groups"),
    ("target_nvptx", "target_contract"),
    ("target_amdgcn", "gpu_builtins"),
    ("target_amdgcn", "shuffle_groups"),
    ("target_amdgcn", "target_contract"),
    ("target_spirv", "gpu_builtins"),
    ("target_spirv", "shuffle_groups"),
    ("target_spirv", "target_contract"),
    ("current_target", "target_contract"),
    ("current_target", "target_host"),
    ("device_math", "current_target"),
    ("backend_interface", "device_info"),
    ("plugin_loader", "backend_interface"),
    ("device_selection", "device_info"),
    ("submission", "backend_interface"),
    ("host_tasks", "submission"),
    ("recording_backend", "backend_interface"),
    ("usm", "backend_interface"),
    ("usm", "submission"),
    ("kernel_registry", "backend_interface"),
    ("kernel_registry", "kernel_slots"),
    ("runtime_root", "backend_interface"),
    ("runtime_root", "device_info"),
    ("runtime_root", "device_selection"),
    ("runtime_root", "host_tasks"),
    ("runtime_root", "kernel_registry"),
    ("runtime_root", "plugin_loader"),
    ("runtime_root", "submission"),
    ("runtime_root", "usm"),
    ("host", "allocation_table"),
    ("host", "work_group_runner"),
    ("gpu_driver", "allocation_table"),
    ("gpu_driver", "launch_groups"),
    ("cuda_interface", "gpu_driver"),
    ("cuda", "cuda_interface"),
    ("cuda", "gpu_driver"),
    ("hip", "cuda_interface"),
    ("hip", "gpu_driver"),
    ("level_zero", "gpu_driver"),
    ("host_target", "driver"),
    ("nvptx_target", "driver"),
    ("amdgcn_target", "driver"),
    ("spirv_target", "driver"),
    ("launch_shapes", "commands"),
    ("combining_tree", "commands"),
    ("launch_options", "commands"),
    ("launch_options", "kernel_entry"),
    ("kernel_entry", "commands"),
    ("launch", "commands"),
    ("launch", "kernel_entry"),
    ("memory_commands", "commands"),
    ("memory_commands", "launch"),
    ("memory_commands", "launch_shapes"),
    ("image_registration", "library_boundary"),
    ("index_space", "atomics"),
    ("group_algorithms", "atomics"),
    ("group_algorithms", "index_space"),
    ("item_shapes", "index_space"),
    ("access_modes", "properties"),
    ("shared_buffer", "buffer_requests"),
    ("shared_buffer", "event_tickets"),
    ("shared_buffer", "shared_queue"),
    ("buffers", "access_modes"),
    ("buffers", "buffer_requests"),
    ("buffers", "device_copyable"),
    ("buffers", "devices"),
    ("buffers", "event_tickets"),
    ("buffers", "exceptions"),
    ("buffers", "index_space"),
    ("buffers", "library_boundary"),
    ("buffers", "properties"),
    ("buffers", "shared_buffer"),
    ("buffers", "shared_queue"),
    ("accessors", "access_modes"),
    ("accessors", "buffers"),
    ("accessors", "exceptions"),
    ("accessors", "index_space"),
    ("accessors", "memory_spaces"),
    ("accessors", "properties"),
    ("reduction", "buffers"),
    ("reduction", "device_copyable"),
    ("reduction", "exceptions"),
    ("reduction", "group_algorithms"),
    ("reduction", "index_space"),
    ("reduction", "item_shapes"),
    ("reduction", "properties"),
    ("reduction", "span"),
    ("memory_spaces", "atomics"),
    ("memory_spaces", "index_space"),
    ("memory_spaces", "properties"),
    ("vector_types", "atomics"),
    ("vector_types", "memory_spaces"),
    ("math", "atomics"),
    ("math", "memory_spaces"),
    ("math", "vector_types"),
    ("devices", "atomics"),
    ("devices", "exceptions"),
    ("devices", "index_space"),
    ("devices", "library_boundary"),
    ("devices", "properties"),
    ("shared_queue", "event_tickets"),
    ("events", "devices"),
    ("events", "event_tickets"),
    ("events", "exceptions"),
    ("events", "library_boundary"),
    ("events", "shared_queue"),
    ("queues", "access_modes"),
    ("queues", "accessors"),
    ("queues", "buffers"),
    ("queues", "devices"),
    ("queues", "event_tickets"),
    ("queues", "events"),
    ("queues", "exceptions"),
    ("queues", "index_space"),
    ("queues", "item_shapes"),
    ("queues", "library_boundary"),
    ("queues", "memory_spaces"),
    ("queues", "properties"),
    ("queues", "reduction"),
    ("queues", "shared_queue"),
    ("usm_allocation", "devices"),
    ("usm_allocation", "exceptions"),
    ("usm_allocation", "library_boundary"),
    ("usm_allocation", "properties"),
    ("usm_allocation", "queues"),
    ("matrix_products", "device_info"),
    ("matrix", "property_lists"),
    ("kernel_properties", "property_lists"),
    ("enqueue_functions", "property_lists"),
    ("device_architecture", "device_info"),
    ("intel_device_info", "device_info"),
    ("group_progress", "backend_interface"),
    ("group_progress", "device_info"),
    ("group_progress", "submission"),
    ("forward_progress", "property_lists"),
    ("kernel_bundles", "devices"),
    ("kernel_bundles", "exceptions"),
    ("kernel_bundles", "library_boundary"),
    ("queues", "kernel_bundles"),
    ("backend_interface", "kernel_slots"),
    ("recording_backend", "kernel_slots"),
    ("external_resources", "backend_interface"),
    ("external_resources", "device_info"),
    ("peer_access", "backend_interface"),
    ("graph", "backend_interface"),
    ("graph", "submission"),
    ("graph", "usm"),
    ("graph_recording", "event_tickets"),
    ("shared_graphs", "event_tickets"),
    ("shared_graphs", "events"),
    ("shared_graphs", "graph_recording"),
    ("shared_graphs", "shared_queue"),
    ("queues", "graph_recording"),
    ("queues", "shared_graphs"),
})
K_MODULE_FUNCTION = "sushisycl_add_module"
K_PUBLIC_DEPENDS = "DEPENDS"
K_PRIVATE_DEPENDS = "PRIVATE_DEPENDS"
K_INTERNAL_MARK = "INTERNAL"
K_PRIVATE_DEPENDS_ALSO: tuple[str, ...] = ()
K_CLOSED = False
K_MACRO_PREFIXES: tuple[str, ...] = ()
K_LOG_PREFIX = "SY"
K_CONSOLE_PATHS: tuple[str, ...] = ("cli",)
K_DESIGN_TOPICS = True
K_FOLDER_CEILING = 60
K_CLOSED_GRACE_DAYS = 0
K_ARCHIVE_UNTRACKED = True
K_TOOLING_PACKAGE = 'sushicore'
K_TOOLING_MINIMUM_VERSION = '0.27.1'
K_TOOLING_SIBLING_SOURCE = 'sushicore/source'
K_LICENSE_HOLDER = 'Mustafa Garip & Sushi Systems'
K_LICENSE_COMPANY = 'Sushi Systems'
K_LICENSE_SITE = 'https://sushisystems.io'
K_LICENSE_OPEN_LINES = ('Licensed under the Apache License 2.0. See LICENSE.',)
K_LICENSE_CLOSED_LINES = ('All rights reserved. No licence is granted.',)
K_LICENSE_OPEN_BOX_LINES = ('Licensed under the Apache License, Version 2.0 (the "License"); you', 'may not use this file except in compliance with the License. You may', 'obtain a copy of the License at', '', '    https://www.apache.org/licenses/LICENSE-2.0', '', 'Unless required by applicable law or agreed to in writing, software', 'distributed under the License is distributed on an "AS IS" BASIS,', 'WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or', 'implied. See the License for the specific language governing', 'permissions and limitations under the License.')
K_LICENSE_CLOSED_BOX_LINES = ('All rights reserved.', '', 'This file is proprietary and confidential. No licence is granted.', 'Copying, modifying, distributing or using it, in whole or in part,', 'requires prior written permission from Sushi Systems.')
K_LOGGER_MACRO_PREFIX = 'SL'
K_LOGGER_NAMESPACE = 'SushiLog'
K_LOGGER_C_PREFIX = 'sl_'
K_MODULE_MANIFEST = 'sushi-module.toml'
K_MODULE_DEPENDENCY_FILE = 'cli/sushistack.deps.toml'
K_MODULE_HEADINGS = ('## Standalone', '## With SushiHub')
K_MODULE_WORKSPACE_READ = '\\bhub (?:install|add|link|doctor|status|pin)\\b|SUSHISTACK_HOME|\\.sushistack\\b|workspace\\.toml'

# The umbrella-header rule, read by check_umbrella: the umbrella and the files that may include it.
K_UMBRELLA_HEADERS: tuple[str, ...] = ()
K_UMBRELLA_INCLUDE_NAMES: tuple[str, ...] = ()
K_UMBRELLA_USERS: tuple[str, ...] = ("tests/**/umbrella/compile_*.cpp", "tests/package/**")
K_UMBRELLA_SCANNED: tuple[str, ...] = ("modules/**/*.hpp", "modules/**/*.cpp", "tests/**/*.cpp", "tests/**/*.hpp")
K_UMBRELLA_PUBLIC: tuple[str, ...] = ("modules/*/*/include/**/*.hpp",)
K_UMBRELLA_EXCLUDED: tuple[str, ...] = ()


# The time limits of the testing skill, read by the budget reader of the sushicore package.
K_TEST_TIMES: dict[str, float] = {
    "small_test_s": 0.1,
    "medium_test_s": 5,
    "large_test_s": 30,
    "pre_merge_s": 600,
}
