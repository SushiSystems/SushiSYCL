# SushiSYCLDependencies.cmake
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Finds the Sushi libraries this tree links. `sy` builds or reuses the package of each, as
# cli/sushistack.deps.toml pins it, and passes its folder; nothing is built or downloaded here.

find_package(SushiLog CONFIG)
if(NOT SushiLog_FOUND)
    message(FATAL_ERROR
        "SushiSYCL needs SushiLog. `sy setup` fetches it and `sy build` hands its package to this "
        "configure; a configure by hand names the package with -DSushiLog_DIR=<folder>.")
endif()
message(STATUS "Found SushiLog ${SushiLog_VERSION}: ${SushiLog_DIR}")
