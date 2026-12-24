# SushiSYCLTiers.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The module order of the repository, stated once. tools/settings.py holds the checkers' copy, and
# tools/tests/test_layering_table.py fails when the two tier orders differ.

# Lowest tier first.
set(SUSHISYCL_TIER_ORDER
    foundation
    device
    runtime
    backend
    compiler
    direct
    api
    extension
    umbrella)

# Module, then its tier. A dependency is listed before its consumer.
set(SUSHISYCL_MODULE_TIERS
    version             foundation
    status              foundation
    logging             foundation
    dynamic_library     foundation
    cpu_info            foundation
    worker_pool         foundation
    device_image        foundation
    fiber               foundation
    target_contract     device
    target_host         device
    gpu_builtins        device
    shuffle_groups      device
    target_nvptx        device
    target_amdgcn       device
    target_spirv        device
    current_target      device
    device_math         device
    device_info         runtime
    kernel_slots        runtime
    backend_interface   runtime
    kernel_registry     runtime
    plugin_loader       runtime
    device_selection    runtime
    submission          runtime
    host_tasks          runtime
    recording_backend   runtime
    usm                 runtime
    runtime_root        runtime
    matrix_products     runtime
    device_architecture runtime
    intel_device_info   runtime
    group_progress      runtime
    external_resources  runtime
    peer_access         runtime
    graph               runtime
    work_group_runner   backend
    allocation_table    backend
    launch_groups       backend
    gpu_driver          backend
    cuda_interface      backend
    cuda                backend
    hip                 backend
    level_zero          backend
    host                backend
    driver              compiler
    host_target         compiler
    nvptx_target        compiler
    amdgcn_target       compiler
    spirv_target        compiler
    commands            direct
    launch_shapes       direct
    work_groups         direct
    combining_tree      direct
    kernel_entry        direct
    launch_options      direct
    launch              direct
    memory_commands     direct
    feature_macros      api
    library_boundary    api
    image_registration  api
    exceptions          api
    properties          api
    atomics             api
    index_space         api
    group_algorithms    api
    item_shapes         api
    memory_spaces       api
    vector_types        api
    math                api
    device_copyable     api
    event_tickets       api
    graph_recording     api
    devices             api
    shared_queue        api
    events              api
    shared_graphs       api
    access_modes        api
    buffer_requests     api
    shared_buffer       api
    buffers             api
    accessors           api
    span                api
    reduction           api
    kernel_bundles      api
    queues              api
    usm_allocation      api
    property_lists      extension
    matrix              extension
    kernel_properties   extension
    enqueue_functions   extension
    architectures       extension
    intel_descriptors   extension
    forward_progress    extension
    peer_memory         extension
    imported_resources  extension
    oneapi_graph        extension
    spec_headers        umbrella)

# Consumer, then dependency: the edges allowed between two modules of one tier.
set(SUSHISYCL_SAME_TIER_EDGES
    target_host         target_contract
    gpu_builtins        target_contract
    shuffle_groups      target_contract
    target_nvptx        gpu_builtins
    target_nvptx        shuffle_groups
    target_nvptx        target_contract
    target_amdgcn       gpu_builtins
    target_amdgcn       shuffle_groups
    target_amdgcn       target_contract
    target_spirv        gpu_builtins
    target_spirv        shuffle_groups
    target_spirv        target_contract
    current_target      target_contract
    current_target      target_host
    device_math         current_target
    backend_interface   device_info
    plugin_loader       backend_interface
    device_selection    device_info
    submission          backend_interface
    host_tasks          submission
    recording_backend   backend_interface
    usm                 backend_interface
    usm                 submission
    kernel_registry     backend_interface
    kernel_registry     kernel_slots
    runtime_root        backend_interface
    runtime_root        device_info
    runtime_root        device_selection
    runtime_root        host_tasks
    runtime_root        kernel_registry
    runtime_root        plugin_loader
    runtime_root        submission
    runtime_root        usm
    host                allocation_table
    host                work_group_runner
    gpu_driver          allocation_table
    gpu_driver          launch_groups
    cuda_interface      gpu_driver
    cuda                cuda_interface
    cuda                gpu_driver
    hip                 cuda_interface
    hip                 gpu_driver
    level_zero          gpu_driver
    host_target         driver
    nvptx_target        driver
    amdgcn_target       driver
    spirv_target        driver
    launch_shapes       commands
    combining_tree      commands
    launch_options      commands
    launch_options      kernel_entry
    kernel_entry        commands
    launch              commands
    launch              kernel_entry
    memory_commands     commands
    memory_commands     launch
    memory_commands     launch_shapes
    image_registration  library_boundary
    index_space         atomics
    group_algorithms    atomics
    group_algorithms    index_space
    item_shapes         index_space
    access_modes        properties
    shared_buffer       buffer_requests
    shared_buffer       event_tickets
    shared_buffer       shared_queue
    buffers             access_modes
    buffers             buffer_requests
    buffers             device_copyable
    buffers             devices
    buffers             event_tickets
    buffers             exceptions
    buffers             index_space
    buffers             library_boundary
    buffers             properties
    buffers             shared_buffer
    buffers             shared_queue
    accessors           access_modes
    accessors           buffers
    accessors           exceptions
    accessors           index_space
    accessors           memory_spaces
    accessors           properties
    reduction           buffers
    reduction           device_copyable
    reduction           exceptions
    reduction           group_algorithms
    reduction           index_space
    reduction           item_shapes
    reduction           properties
    reduction           span
    memory_spaces       atomics
    memory_spaces       index_space
    memory_spaces       properties
    vector_types        atomics
    vector_types        memory_spaces
    math                atomics
    math                memory_spaces
    math                vector_types
    devices             atomics
    devices             exceptions
    devices             index_space
    devices             library_boundary
    devices             properties
    shared_queue        event_tickets
    events              devices
    events              event_tickets
    events              exceptions
    events              library_boundary
    events              shared_queue
    queues              access_modes
    queues              accessors
    queues              buffers
    queues              devices
    queues              event_tickets
    queues              events
    queues              exceptions
    queues              index_space
    queues              item_shapes
    queues              library_boundary
    queues              memory_spaces
    queues              properties
    queues              reduction
    queues              shared_queue
    usm_allocation      devices
    usm_allocation      exceptions
    usm_allocation      library_boundary
    usm_allocation      properties
    usm_allocation      queues
    matrix_products     device_info
    matrix              property_lists
    kernel_properties   property_lists
    enqueue_functions   property_lists
    device_architecture device_info
    intel_device_info   device_info
    group_progress      backend_interface
    group_progress      device_info
    group_progress      submission
    forward_progress    property_lists
    kernel_bundles      devices
    kernel_bundles      exceptions
    kernel_bundles      library_boundary
    queues              kernel_bundles
    backend_interface   kernel_slots
    recording_backend   kernel_slots
    external_resources  backend_interface
    external_resources  device_info
    peer_access         backend_interface
    graph               backend_interface
    graph               submission
    graph               usm
    graph_recording     event_tickets
    shared_graphs       event_tickets
    shared_graphs       events
    shared_graphs       graph_recording
    shared_graphs       shared_queue
    queues              graph_recording
    queues              shared_graphs)

# Sets <out> to the tier of <module>, or to an empty string for a module the table lacks.
function(sushisycl_module_tier module out)
    set(result "")
    list(LENGTH SUSHISYCL_MODULE_TIERS length)
    math(EXPR last "${length} - 2")
    foreach(position RANGE 0 ${last} 2)
        list(GET SUSHISYCL_MODULE_TIERS ${position} name)
        if(name STREQUAL "${module}")
            math(EXPR tier_position "${position} + 1")
            list(GET SUSHISYCL_MODULE_TIERS ${tier_position} result)
            break()
        endif()
    endforeach()
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

# Sets <out> to "<tier>/<module>" for every module, in table order.
function(sushisycl_module_folders out)
    set(folders "")
    list(LENGTH SUSHISYCL_MODULE_TIERS length)
    math(EXPR last "${length} - 2")
    foreach(position RANGE 0 ${last} 2)
        math(EXPR tier_position "${position} + 1")
        list(GET SUSHISYCL_MODULE_TIERS ${position} name)
        list(GET SUSHISYCL_MODULE_TIERS ${tier_position} tier)
        list(APPEND folders "${tier}/${name}")
    endforeach()
    set(${out} "${folders}" PARENT_SCOPE)
endfunction()

# Sets <out> to TRUE when SUSHISYCL_SAME_TIER_EDGES lists <consumer> -> <dependency>.
function(sushisycl_same_tier_edge_allowed consumer dependency out)
    set(result FALSE)
    list(LENGTH SUSHISYCL_SAME_TIER_EDGES length)
    if(length GREATER 0)
        math(EXPR last "${length} - 2")
        foreach(position RANGE 0 ${last} 2)
            math(EXPR dependency_position "${position} + 1")
            list(GET SUSHISYCL_SAME_TIER_EDGES ${position} edge_consumer)
            list(GET SUSHISYCL_SAME_TIER_EDGES ${dependency_position} edge_dependency)
            if(edge_consumer STREQUAL "${consumer}" AND edge_dependency STREQUAL "${dependency}")
                set(result TRUE)
                break()
            endif()
        endforeach()
    endif()
    set(${out} ${result} PARENT_SCOPE)
endfunction()
