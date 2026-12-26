# SushiSYCLInstall.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Installs and exports the library target, the compiler launcher, the headers and the package files,
# and installs the plugins and SushiLog's runtime file beside the library.

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(SY_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/SushiSYCL"
    CACHE STRING "Where the SushiSYCL CMake package files are installed")

# Sets <out> to the installed folder of the plugins: that of the runtime library, bin/ on Windows and
# lib/ elsewhere.
function(sushisycl_installed_plugin_folder out)
    set(${out} "${CMAKE_INSTALL_LIBDIR}" PARENT_SCOPE)
    if(WIN32)
        set(${out} "${CMAKE_INSTALL_BINDIR}" PARENT_SCOPE)
    endif()
endfunction()

# Installs what the library loads while a program runs: the plugins, where the runtime looks for
# them, and SushiLog.
function(sushisycl_install_runtime_files)
    get_property(plugins GLOBAL PROPERTY SUSHISYCL_PLUGINS)
    sushisycl_installed_plugin_folder(folder)
    foreach(plugin IN LISTS plugins)
        install(TARGETS ${plugin} LIBRARY DESTINATION "${folder}")
    endforeach()
    install(IMPORTED_RUNTIME_ARTIFACTS SushiLog::SushiLog
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    if(NOT WIN32)
        set_target_properties(sushisycl ${plugins} PROPERTIES INSTALL_RPATH "$ORIGIN")
    endif()
endfunction()

# Installs sushisycl++ as SushiSYCL::Compiler with its settings and the headers of its device passes
# beside it, and add_sycl_to_target().
function(sushisycl_install_compiler)
    if(NOT TARGET sushisycl_cxx)
        return()
    endif()
    install(TARGETS sushisycl_cxx
        EXPORT SushiSYCLTargets
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    # The installation may be moved, so the settings name its plugins from the program's folder.
    sushisycl_installed_plugin_folder(plugins)
    cmake_path(ABSOLUTE_PATH plugins BASE_DIRECTORY "${CMAKE_INSTALL_PREFIX}")
    set(programs "${CMAKE_INSTALL_BINDIR}")
    cmake_path(ABSOLUTE_PATH programs BASE_DIRECTORY "${CMAKE_INSTALL_PREFIX}")
    cmake_path(RELATIVE_PATH plugins BASE_DIRECTORY "${programs}")
    set(settings "${PROJECT_BINARY_DIR}/installed_settings/sushisycl.toml")
    sushisycl_write_driver_settings("${settings}" "${plugins}")
    install(FILES "${settings}" DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(DIRECTORY "${SUSHISYCL_DRIVER_FOLDER}/sushisycl_device_headers"
        DESTINATION "${CMAKE_INSTALL_BINDIR}")
    install(FILES
        "${SY_CMAKE_DIR}/SushiSYCLAddToTarget.cmake"
        "${SY_CMAKE_DIR}/SushiSYCLCompile.cmake"
        DESTINATION "${SY_INSTALL_CMAKEDIR}")
endfunction()

# Installs the licence of what the package ships, one folder per component as every Sushi toolchain
# has it, so a product that carries the runtime finds the terms beside it.
function(sushisycl_install_licences)
    set(folder "${CMAKE_INSTALL_DATADIR}/licenses/sushisycl/sushisycl")
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" DESTINATION "${folder}" RENAME LICENSE.TXT)
    install(FILES "${PROJECT_SOURCE_DIR}/NOTICE.md" DESTINATION "${folder}")
endfunction()

# Installs sushisycl, every public include root, the export set and
# the package configuration. Call it after sushisycl_compose_library().
function(sushisycl_install_package)
    get_property(include_roots GLOBAL PROPERTY SUSHISYCL_INCLUDE_ROOTS)

    set(install_targets sushisycl)
    install(TARGETS ${install_targets}
        EXPORT SushiSYCLTargets
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

    sushisycl_install_runtime_files()
    sushisycl_install_compiler()
    sushisycl_install_licences()

    foreach(include_root IN LISTS include_roots)
        install(DIRECTORY "${include_root}/"
            DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
            FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h")
    endforeach()

    install(EXPORT SushiSYCLTargets
        FILE SushiSYCLTargets.cmake
        NAMESPACE SushiSYCL::
        DESTINATION "${SY_INSTALL_CMAKEDIR}")

    # The build tree is exported too, so a project that adds SushiSYCL as a subdirectory and
    # exports its own build tree finds SushiSYCL's targets in an export set.
    export(EXPORT SushiSYCLTargets
        FILE "${PROJECT_BINARY_DIR}/SushiSYCLTargets.cmake"
        NAMESPACE SushiSYCL::)

    configure_package_config_file(
        "${SY_CMAKE_DIR}/SushiSYCLConfig.cmake.in"
        "${PROJECT_BINARY_DIR}/SushiSYCLConfig.cmake"
        INSTALL_DESTINATION "${SY_INSTALL_CMAKEDIR}")

    # Before 1.0 a minor release may break the interface, so 0.1 is not handed 0.2.
    write_basic_package_version_file(
        "${PROJECT_BINARY_DIR}/SushiSYCLConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMinorVersion)

    install(FILES
        "${PROJECT_BINARY_DIR}/SushiSYCLConfig.cmake"
        "${PROJECT_BINARY_DIR}/SushiSYCLConfigVersion.cmake"
        DESTINATION "${SY_INSTALL_CMAKEDIR}")
endfunction()
