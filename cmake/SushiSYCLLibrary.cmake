# SushiSYCLLibrary.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Composes the module include roots and sources into one library target, sushisycl
# (SushiSYCL::SushiSYCL), which links the internal modules they depend on privately. It is shared and only
# shared: a process holds one SYCL runtime, so every image of the process registers its kernels
# with the same one.

# Declares one library target over the recorded sources. They compile as C++26; a consumer is held
# to C++17 and later, the modes every public header compiles in.
function(sushisycl_add_library_target target kind export_name)
    get_property(sources       GLOBAL PROPERTY SUSHISYCL_SOURCES)
    get_property(include_roots GLOBAL PROPERTY SUSHISYCL_INCLUDE_ROOTS)
    get_property(source_roots  GLOBAL PROPERTY SUSHISYCL_SOURCE_ROOTS)
    get_property(internals     GLOBAL PROPERTY SUSHISYCL_INTERNAL_LIBRARIES)
    find_package(Threads REQUIRED)

    add_library(${target} ${kind} ${sources})
    add_library(SushiSYCL::${export_name} ALIAS ${target})
    foreach(include_root IN LISTS include_roots)
        target_include_directories(${target} PUBLIC "$<BUILD_INTERFACE:${include_root}>")
    endforeach()
    target_include_directories(${target} PUBLIC "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
    target_include_directories(${target} PRIVATE ${source_roots})
    target_link_libraries(${target} PUBLIC Threads::Threads PRIVATE ${internals})
    target_compile_features(${target} PUBLIC cxx_std_17)
    sushisycl_apply_build_policy(${target})
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 26
        CXX_STANDARD_REQUIRED ON
        POSITION_INDEPENDENT_CODE ON
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        EXPORT_NAME ${export_name})
endfunction()

function(sushisycl_compose_library)
    # Before 1.0 a minor release may break the ABI, so the minor number is part of the name.
    if(PROJECT_VERSION_MAJOR EQUAL 0)
        set(soversion "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
    else()
        set(soversion "${PROJECT_VERSION_MAJOR}")
    endif()

    sushisycl_add_library_target(sushisycl SHARED SushiSYCL)
    target_compile_definitions(sushisycl PRIVATE SUSHISYCL_EXPORTS)
    sushi_precompile_headers(sushisycl)
    set_target_properties(sushisycl PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${soversion}
        OUTPUT_NAME sushisycl)

endfunction()
