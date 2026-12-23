# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(NAME logging TIER foundation INTERNAL HEADER_ONLY)
target_link_libraries(sushisycl_module_logging INTERFACE SushiLog::SushiLog)
