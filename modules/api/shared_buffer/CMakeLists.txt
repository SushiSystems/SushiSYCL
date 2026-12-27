# CMakeLists.txt
# SushiSYCL - https://github.com/SushiSystems/SushiSYCL
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushisycl_add_module(
    NAME shared_buffer TIER api INTERNAL
    SOURCES
        access_user.cpp
        buffer_copies.cpp
        command_accesses.cpp
        earlier_users.cpp
        final_data.cpp
        host_access.cpp
        mutex_keeper.cpp
        mutex_keepers.cpp
        shared_buffer.cpp
    DEPENDS buffer_requests event_tickets shared_queue status submission usm
    PRIVATE_DEPENDS backend_interface logging)
