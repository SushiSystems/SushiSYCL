# SushiSYCLTests.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# One function builds the test program of a module and one that of an application. The tests of a
# module sit in tests/<tier>/<module>/, the mirror of its folder under modules/, those of an
# application in tests/applications/<application>/, and each folder builds one program.
#
# A test's size is its GoogleTest suite-name prefix: Small_*, Medium_* and Large_*, registered
# with the label small, medium or large and a timeout of 1, 10 or 120 seconds per case. The cases
# of a program run in shards per size, <program>.<size>_shard_<i>of<N>. A test named in
# SY_QUARANTINED_TESTS keeps its size, gains the quarantined label and runs apart.
# `sy test --label <size>` runs one label.

# Puts the cmake folder of the installed sushicore package on CMAKE_MODULE_PATH, where
# include(SushiTestSupport) looks. The CLI passes the folder itself; a configure from
# CMakePresets.json asks the Python interpreter's sushicore for it, so no machine path is kept.
function(sushisycl_find_sushicore_modules)
    foreach(folder IN LISTS CMAKE_MODULE_PATH)
        if(EXISTS "${folder}/SushiTestSupport.cmake")
            return()
        endif()
    endforeach()
    find_package(Python 3.11 QUIET COMPONENTS Interpreter)
    if(NOT Python_Interpreter_FOUND)
        message(FATAL_ERROR "include(SushiTestSupport) needs the sushicore package, and no "
                            "Python 3.11 interpreter was found to ask for its cmake folder")
    endif()
    execute_process(
        COMMAND "${Python_EXECUTABLE}" -c
                "import sushicore.cmake_modules as m; print(m.K_CMAKE_MODULES.as_posix())"
        OUTPUT_VARIABLE folder
        ERROR_VARIABLE error
        RESULT_VARIABLE result
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT result EQUAL 0 OR NOT EXISTS "${folder}/SushiTestSupport.cmake")
        message(FATAL_ERROR "${Python_EXECUTABLE} has no sushicore package with "
                            "SushiTestSupport.cmake; install the CLI with pip install -e ./cli. "
                            "${error}")
    endif()
    message(STATUS "Found the sushicore CMake modules: ${folder}")
    set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${folder}" PARENT_SCOPE)
endfunction()

# Suite.Case names of the intermittent tests, each with its backlog entry.
set(SY_QUARANTINED_TESTS "")

if(NOT SY_BUILD_TESTS)
    function(sushisycl_add_module_tests)
    endfunction()
    function(sushisycl_add_application_tests)
    endfunction()
    return()
endif()

# sushi_test_support() of the sushicore package, whose cmake folder the function above finds.
sushisycl_find_sushicore_modules()
include(SushiTestSupport)

enable_testing()

# The installed GoogleTest is the one of the vcpkg tree the CLI names, or the distribution's. A
# copy that only lies beside a program on PATH, such as a conda one, is never taken, nor one older
# than the pinned release. A checkout with neither builds the pinned release with the tests.
if(NOT TARGET GTest::gtest)
    find_package(GTest 1.14 CONFIG QUIET NO_SYSTEM_ENVIRONMENT_PATH)
    if(GTest_FOUND)
        message(STATUS "GoogleTest ${GTest_VERSION}: ${GTest_DIR}")
    endif()
endif()
if(NOT TARGET GTest::gtest)
    message(STATUS "GoogleTest v1.14.0: none is installed, so the pinned release is fetched")
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
        URL_HASH SHA256=8ad598c73ad796e0d8280b082cebd82a630d73e73cd3c70057938a6501bba5d7
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# The cases one CTest test runs, per size. A process pays its start-up (the runtime, the logger)
# once, so a case run alone is mostly start-up. A shard runs its share of a program's cases in
# one process, and the share follows the cost of a case of its size: a small case is a few
# milliseconds, so 300 of them are a few seconds and the run still spreads over every core; a
# medium case uses threads or files and takes up to 5 s, so 25 keep a shard well under a minute;
# a large case takes up to 120 s and runs alone.
set(SY_SHARD_CASES_SMALL 300)
set(SY_SHARD_CASES_MEDIUM 25)
set(SY_SHARD_CASES_LARGE 1)

# Where each shard writes its per-case GoogleTest XML; the time reader reads the folder, so the
# per-case limits of the testing skill still apply to a case run inside a shard.
set(SY_GTEST_RESULTS_DIR "${PROJECT_BINARY_DIR}/test_results/gtest")

# Counts the cases of <sources> whose suite opens with <prefix> and sets <out_var> to the count.
# A TEST_P or TYPED_TEST_P counts once however many instances it gets, so the count is a floor.
# The suite prefix names the size for TEST_P too, because the suite name of a TEST_P carries it
# and its instantiation is named Small_<x>/<suite>.<case>/<n>.
function(sushisycl_count_cases out_var prefix)
    set(count 0)
    foreach(source IN LISTS ARGN)
        file(READ "${source}" text)
        string(REGEX MATCHALL "(TEST|TEST_F|TEST_P|TYPED_TEST|TYPED_TEST_P)[ \t]*[(][ \t\r\n]*${prefix}[A-Za-z0-9_]*"
            declarations "${text}")
        list(LENGTH declarations declared)
        math(EXPR count "${count} + ${declared}")
    endforeach()
    set(${out_var} ${count} PARENT_SCOPE)
endfunction()

# Registers one CTest test that runs <program> with <filter>, as shard <index> of <shards>.
# GoogleTest splits the filtered cases round-robin by GTEST_TOTAL_SHARDS and GTEST_SHARD_INDEX,
# and the test writes its per-case XML under SY_GTEST_RESULTS_DIR. GTEST_SHUFFLE and
# GTEST_RANDOM_SEED of the calling environment reach it. More arguments are variables of its
# environment, <NAME>=<value>.
function(sushisycl_add_shard_test program name filter labels timeout index shards)
    add_test(NAME ${name}
        COMMAND ${program} --gtest_filter=${filter}
            --gtest_output=xml:${SY_GTEST_RESULTS_DIR}/${name}.xml)
    set_tests_properties(${name} PROPERTIES
        LABELS "${labels}"
        TIMEOUT ${timeout}
        ENVIRONMENT "GTEST_TOTAL_SHARDS=${shards};GTEST_SHARD_INDEX=${index};${ARGN}")
    # A large shard runs on the real accelerator, of which the resource file CTest gets holds one
    # slot each, so two large shards never share one.
    if("large" IN_LIST labels)
        set_tests_properties(${name} PROPERTIES RESOURCE_GROUPS "gpus:1")
    endif()
endfunction()

# Registers the cases of <program> of one size in shards, with the size's label and a timeout of
# the case timeout times the cases of a shard. The quarantined cases of the size run apart in one
# test that also carries `quarantined`, and a GoogleTest filter after '-' leaves them out of the
# shards. <size_group> is "<prefix>|<label>|<case timeout>".
function(sushisycl_register_size_shards program module size_group)
    string(REPLACE "|" ";" parts "${size_group}")
    list(GET parts 0 prefix)
    list(GET parts 1 label)
    list(GET parts 2 case_timeout)
    # What a small or medium test promises must not depend on the GPU of the machine.
    set(environment "")
    if(NOT label STREQUAL "large")
        set(environment "SY_DEVICE_FILTER=host")
    endif()
    string(TOUPPER "${label}" upper)
    sushisycl_count_cases(cases "${prefix}" ${ARGN})

    # An instantiated suite is named <instance>/<suite>, so each pattern also carries the slash.
    set(quarantined "")
    set(quarantined_cases 0)
    foreach(name IN LISTS SY_QUARANTINED_TESTS)
        if(name MATCHES "^${prefix}")
            list(APPEND quarantined "${name}" "*/${name}")
            math(EXPR quarantined_cases "${quarantined_cases} + 1")
        endif()
    endforeach()
    set(filter "${prefix}*:*/${prefix}*")
    if(quarantined)
        list(JOIN quarantined ":" quarantined_filter)
        string(APPEND filter "-${quarantined_filter}")
        math(EXPR quarantined_timeout "${case_timeout} * ${quarantined_cases}")
        sushisycl_add_shard_test(${program} ${program}.${label}_quarantined
            "${quarantined_filter}" "${label};${module};quarantined" ${quarantined_timeout} 0 1
            ${environment})
        math(EXPR cases "${cases} - ${quarantined_cases}")
    endif()
    if(cases LESS 1)
        return()
    endif()

    math(EXPR shards "(${cases} + ${SY_SHARD_CASES_${upper}} - 1) / ${SY_SHARD_CASES_${upper}}")
    math(EXPR shard_cases "(${cases} + ${shards} - 1) / ${shards}")
    math(EXPR timeout "${case_timeout} * ${shard_cases}")
    math(EXPR last "${shards} - 1")
    foreach(index RANGE ${last})
        sushisycl_add_shard_test(${program} ${program}.${label}_shard_${index}of${shards}
            "${filter}" "${label};${module}" ${timeout} ${index} ${shards} ${environment})
    endforeach()
endfunction()

# Registers the tests of <program> in shards, one block per size: Small_, Medium_ and Large_ with
# the label small, medium or large and a timeout per case of 1, 10 or 120 seconds. The cases are
# counted in the source files that follow the module name, given by absolute path. This is the one
# function that registers shards.
function(sushisycl_register_sized_tests program module)
    set(groups "Small_|small|1" "Medium_|medium|10" "Large_|large|120")
    foreach(group IN LISTS groups)
        sushisycl_register_size_shards(${program} ${module} "${group}" ${ARGN})
    endforeach()
endfunction()

# Sets <out_vendor> and <out_backend> to the vendor of the GPU target <target> and to the backend
# that runs its images.
function(sushisycl_backend_of_target target out_vendor out_backend)
    foreach(row IN ITEMS "nvidia_gpu_|nvidia|cuda" "amd_gpu_|amd|hip" "spir64|intel|level_zero")
        string(REPLACE "|" ";" parts "${row}")
        list(GET parts 0 prefix)
        if(target MATCHES "^${prefix}")
            list(GET parts 1 vendor)
            list(GET parts 2 backend)
            set(${out_vendor} ${vendor} PARENT_SCOPE)
            set(${out_backend} ${backend} PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(FATAL_ERROR "SY_GPU_TARGETS: no backend runs the target '${target}'.")
endfunction()

# Registers the cases of <suites> once more for each vendor of SY_GPU_TARGETS, on its GPU: with the
# label large and the vendor's, and with the vendor's backend alone in SY_DEVICE_FILTER. The cases
# are counted in the source files that follow, each of which is compiled in two modes.
function(sushisycl_register_gpu_shards program module suites)
    set(cases 0)
    set(patterns "")
    foreach(suite IN LISTS suites)
        sushisycl_count_cases(declared "${suite}" ${ARGN})
        if(declared EQUAL 0)
            message(FATAL_ERROR "${program}: no kernel source holds the suite '${suite}'.")
        endif()
        math(EXPR cases "${cases} + 2 * ${declared}")
        list(APPEND patterns "${suite}.*")
    endforeach()
    list(JOIN patterns ":" filter)
    math(EXPR shards "(${cases} + ${SY_SHARD_CASES_MEDIUM} - 1) / ${SY_SHARD_CASES_MEDIUM}")
    math(EXPR timeout "10 * (${cases} + ${shards} - 1) / ${shards}")
    math(EXPR last "${shards} - 1")
    set(vendors "")
    foreach(target IN LISTS SY_GPU_TARGETS)
        sushisycl_backend_of_target("${target}" vendor backend)
        if(vendor IN_LIST vendors)
            continue()
        endif()
        list(APPEND vendors ${vendor})
        foreach(index RANGE ${last})
            set(shard ${program}.${vendor}_shard_${index}of${shards})
            sushisycl_add_shard_test(${program} ${shard}
                "${filter}" "large;${module};${vendor}" ${timeout} ${index} ${shards}
                "SY_DEVICE_FILTER=${backend}" "SY_SKIP_WITHOUT_DEVICE=1")
            # GoogleTest calls a run passed when skip_without_device.cpp skips all of it.
            set_tests_properties(${shard} PROPERTIES
                SKIP_REGULAR_EXPRESSION "SY_DEVICE_FILTER leaves no device")
        endforeach()
    endforeach()
endfunction()

# sushisycl_add_benchmark(<source> LINK <target>...)
#   Builds the benchmark program of <source>, named sy_bench_<name> for benchmark_<name>.cpp,
#   against the LINK targets, into benchmarks/<config>/ of the build tree. It carries the label
#   benchmark and is never registered with ctest, because a benchmark measures and decides nothing.
function(sushisycl_add_benchmark source)
    cmake_parse_arguments(ARG "" "" "LINK" ${ARGN})
    get_filename_component(file_name "${source}" NAME_WE)
    if(NOT file_name MATCHES "^benchmark_(.+)$")
        message(FATAL_ERROR "sushisycl_add_benchmark(): '${source}' is not benchmark_<name>.cpp.")
    endif()
    set(program "sy_bench_${CMAKE_MATCH_1}")
    add_executable(${program} "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    target_link_libraries(${program} PRIVATE ${ARG_LINK})
    target_include_directories(${program} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    sushisycl_apply_build_policy(${program})
    sushisycl_copy_runtime_files(${program})
    set_target_properties(${program} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/benchmarks/$<CONFIG>"
        LABELS benchmark)
endfunction()

# sushisycl_precompile_kernel_tests(<library>... [ON_GPUS])
#   Gives object libraries with kernel tests, compiled with the same ON_GPUS, the headers of
#   sushisycl_test_pch. Each language mode has its own donor, whose header is written once per pass.
function(sushisycl_precompile_kernel_tests)
    cmake_parse_arguments(ARG "ON_GPUS" "" "" ${ARGN})
    set(suffix "")
    set(on_gpus "")
    if(ARG_ON_GPUS AND SY_GPU_TARGETS)
        set(suffix "_on_gpus")
        set(on_gpus ON_GPUS)
    endif()
    foreach(library IN LISTS ARG_UNPARSED_ARGUMENTS)
        get_target_property(mode ${library} CXX_STANDARD)
        set(donor "sushisycl_kernel_test_pch${suffix}_cxx${mode}")
        if(NOT TARGET ${donor})
            sushi_precompile_headers_donor(${donor}
                EXTRA <gtest/gtest.h>
                LINK $<COMPILE_ONLY:SushiSYCL::SushiSYCL> GTest::gtest
                DEFINITIONS SY_LANGUAGE_NAME=InCxx${mode})
            set_target_properties(${donor} PROPERTIES CXX_STANDARD ${mode})
            sushisycl_apply_build_policy(${donor})
            sushisycl_kernel_targets(targets ${on_gpus})
            sushisycl_compile_kernels(${donor}
                FRONT_END "${SUSHISYCL_KERNEL_FRONT_END}" TARGETS ${targets})
        endif()
        sushi_precompile_headers(${library} REUSE_FROM ${donor})
    endforeach()
endfunction()

# Sets <out_gpu> to those of <sources> that hold one of <suites>, and <out_host> to the others.
function(sushisycl_split_by_suites out_gpu out_host suites)
    set(on_gpu "")
    set(on_host "")
    foreach(source IN LISTS ARGN)
        set(cases 0)
        foreach(suite IN LISTS suites)
            sushisycl_count_cases(declared "${suite}" "${source}")
            math(EXPR cases "${cases} + ${declared}")
        endforeach()
        if(cases)
            list(APPEND on_gpu "${source}")
        else()
            list(APPEND on_host "${source}")
        endif()
    endforeach()
    set(${out_gpu} "${on_gpu}" PARENT_SCOPE)
    set(${out_host} "${on_host}" PARENT_SCOPE)
endfunction()

# sushisycl_add_test_program(<owner> LINK <target>... [SOURCES <file>...] [UNITY_SKIP <file>...]
#                            [KERNEL_SOURCES <file>...] [ON_GPUS [GPU_SUITES <suite>...]])
#
# Builds sy_<owner>_tests from paths relative to the calling folder, against the LINK targets, with
# that folder, tests/ and the sushicore package's test support headers on its include path, so a
# test reaches the package's tolerance helper as "tolerance.hpp". Copies the DLLs it loads beside
# it, refuses a suite with no size prefix, and registers the cases of every size in shards.
#
# KERNEL_SOURCES hold tests with kernels. sushisycl++ compiles each once as C++17 and once as
# C++26, and both are in the program; without a front end for it they are left out. GPU_SUITES are
# those of their suites whose promises hold on every device. With ON_GPUS, for a program with the
# runtime library, the sources of those suites are compiled for SY_GPU_TARGETS too and the suites also
# run there. A source without such a suite is compiled for the host alone.
function(sushisycl_add_test_program owner)
    cmake_parse_arguments(ARG "ON_GPUS" ""
        "LINK;SOURCES;UNITY_SKIP;KERNEL_SOURCES;GPU_SUITES" ${ARGN})
    if(NOT ARG_LINK OR (NOT ARG_SOURCES AND NOT ARG_KERNEL_SOURCES))
        message(FATAL_ERROR "sushisycl_add_test_program(${owner}): LINK and SOURCES are required.")
    endif()
    set(program "sy_${owner}_tests")
    if(NOT SUSHISYCL_KERNEL_FRONT_END)
        set(ARG_KERNEL_SOURCES "")
        set(ARG_GPU_SUITES "")
    endif()
    if(NOT ARG_ON_GPUS OR NOT SY_GPU_TARGETS)
        set(ARG_GPU_SUITES "")
    endif()
    if(NOT ARG_SOURCES AND NOT ARG_KERNEL_SOURCES)
        return()
    endif()
    set(sources "")
    foreach(source IN LISTS ARG_SOURCES)
        list(APPEND sources "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    endforeach()
    set(kernel_sources "")
    foreach(source IN LISTS ARG_KERNEL_SOURCES)
        list(APPEND kernel_sources "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    endforeach()
    if(ARG_GPU_SUITES)
        set(skipper "${PROJECT_SOURCE_DIR}/tests/skip_without_device.cpp")
        list(APPEND sources "${skipper}")
        # The C runtime of Windows calls std::getenv deprecated unless it is told otherwise.
        set_source_files_properties("${skipper}" PROPERTIES
            COMPILE_DEFINITIONS _CRT_SECURE_NO_WARNINGS
            SKIP_PRECOMPILE_HEADERS ON
            SKIP_UNITY_BUILD_INCLUSION ON)
    endif()
    set(kernel_objects "")
    sushisycl_split_by_suites(gpu_sources host_sources "${ARG_GPU_SUITES}" ${kernel_sources})
    if(gpu_sources)
        sushisycl_add_kernel_objects(${program}_gpu_kernels gpu_objects ON_GPUS
            SOURCES ${gpu_sources} LINK ${ARG_LINK} GTest::gtest)
        sushisycl_precompile_kernel_tests(${gpu_objects} ON_GPUS)
        list(APPEND kernel_objects ${gpu_objects})
    endif()
    if(host_sources)
        sushisycl_add_kernel_objects(${program}_kernels host_objects
            SOURCES ${host_sources} LINK ${ARG_LINK} GTest::gtest)
        sushisycl_precompile_kernel_tests(${host_objects})
        list(APPEND kernel_objects ${host_objects})
    endif()
    set(unity_skip "")
    foreach(source IN LISTS ARG_UNITY_SKIP)
        list(APPEND unity_skip "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    endforeach()

    add_executable(${program} ${sources})
    set_target_properties(${program} PROPERTIES LINKER_LANGUAGE CXX)
    target_link_libraries(${program} PRIVATE ${kernel_objects} ${ARG_LINK} GTest::gtest_main)
    target_include_directories(${program} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/tests")
    sushi_test_support(${program})
    sushisycl_apply_build_policy(${program})
    sushisycl_copy_runtime_files(${program})
    if(NOT TARGET sushisycl_test_pch)
        sushi_precompile_headers_donor(sushisycl_test_pch
            EXTRA <gtest/gtest.h>
            LINK $<COMPILE_ONLY:SushiSYCL::SushiSYCL> GTest::gtest_main)
        sushisycl_apply_build_policy(sushisycl_test_pch)
    endif()
    list(LENGTH sources source_count)
    if(source_count GREATER_EQUAL 4)
        sushi_precompile_headers(${program} REUSE_FROM sushisycl_test_pch)
        sushi_unity_tests(${program} SKIP ${unity_skip})
    endif()

    # A suite with no size prefix would register no test, so the build refuses it.
    list(APPEND sources ${kernel_sources})
    set(stamp "${CMAKE_CURRENT_BINARY_DIR}/${program}_sizes.stamp")
    list(JOIN sources "|" joined_sources)
    add_custom_command(
        OUTPUT "${stamp}"
        COMMAND ${CMAKE_COMMAND} "-DSOURCES=${joined_sources}" "-DSTAMP=${stamp}"
            -P "${SY_CMAKE_DIR}/CheckTestSizes.cmake"
        DEPENDS ${sources} "${SY_CMAKE_DIR}/CheckTestSizes.cmake"
        COMMENT "Checking the test sizes of ${program}"
        VERBATIM)
    add_custom_target(${program}_sizes DEPENDS "${stamp}")
    add_dependencies(${program} ${program}_sizes)

    sushisycl_register_sized_tests(${program} ${owner} ${sources})
    if(ARG_GPU_SUITES)
        sushisycl_register_gpu_shards(${program} ${owner} "${ARG_GPU_SUITES}" ${kernel_sources})
    endif()
endfunction()

# sushisycl_add_application_tests(<application> SOURCES <file>...)
#   Builds the test program of an application, called from tests/applications/<application>/. The
#   application keeps its code in the library sushisycl_application_<application>.
function(sushisycl_add_application_tests application)
    sushisycl_add_test_program(${application}
        LINK sushisycl_application_${application} ${ARGN})
endfunction()

# sushisycl_add_module_tests(MODULE <module> [SOURCES <file>...]
#                            [KERNEL_SOURCES <file>... [GPU_SUITES <suite>...]]
#                            [RUNTIME] [BENCHMARKS <file>...])
#   Builds the test program of a module, called from tests/<tier>/<module>/, against the module, and
#   against SushiSYCL::SushiSYCL when that library compiles the module's sources or RUNTIME asks for
#   it. LINK adds a library only its tests use. With SY_BUILD_BENCHMARKS on, each BENCHMARKS file
#   becomes a benchmark program against the same libraries.
function(sushisycl_add_module_tests)
    cmake_parse_arguments(ARG "RUNTIME" "MODULE"
        "SOURCES;KERNEL_SOURCES;GPU_SUITES;BENCHMARKS;UNITY_SKIP;LINK" ${ARGN})
    if("${ARG_MODULE}" STREQUAL "")
        message(FATAL_ERROR "sushisycl_add_module_tests(): MODULE is required.")
    endif()
    set(runtime_library "")
    set(on_gpus "")
    get_target_property(is_in_library sushisycl_module_${ARG_MODULE} SUSHISYCL_IN_RUNTIME_LIBRARY)
    if(is_in_library OR ARG_RUNTIME)
        set(runtime_library SushiSYCL::SushiSYCL)
        set(on_gpus ON_GPUS)
    endif()
    set(libraries sushisycl_module_${ARG_MODULE} ${runtime_library} ${ARG_LINK})
    sushisycl_add_test_program(${ARG_MODULE}
        LINK ${libraries}
        SOURCES ${ARG_SOURCES}
        KERNEL_SOURCES ${ARG_KERNEL_SOURCES}
        GPU_SUITES ${ARG_GPU_SUITES}
        UNITY_SKIP ${ARG_UNITY_SKIP}
        ${on_gpus})
    if(runtime_library AND TARGET sy_${ARG_MODULE}_tests)
        sushisycl_run_beside_the_runtime(sy_${ARG_MODULE}_tests)
    endif()

    if(SY_BUILD_BENCHMARKS)
        foreach(source IN LISTS ARG_BENCHMARKS)
            sushisycl_add_benchmark("${source}" LINK ${libraries})
        endforeach()
    endif()
endfunction()
