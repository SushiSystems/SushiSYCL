/**************************************************************************/
/* fake_level_zero.hpp                                                    */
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
 * @file fake_level_zero.hpp
 * @brief Declares a Level Zero driver for tests that writes its calls down and runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/level_zero/level_zero_backend.hpp>

/// @brief Holds an event of the fake driver.
struct FakeEvent
{
        bool is_reached = false; /**< Says it is signalled. */
        int resets = 0;          /**< Counts how often it was reset. */
};

/// @brief Holds what the fake driver was asked and what it answers.
struct LevelZeroRecord
{
        std::vector<std::string> calls;      /**< Lists the calls in order. */
        std::map<std::string, int> failures; /**< Names the calls that fail, and with what. */
        std::uint32_t api_version = SushiSYCL::LevelZeroBackend::K_API_VERSION; /**< Is offered. */
        SushiSYCL::LevelZeroBackend::DeviceProperties device;                   /**< Is the GPU. */
        /// @brief Lists the memories of the GPU.
        std::vector<SushiSYCL::LevelZeroBackend::DeviceMemoryProperties> memories;
        std::uint32_t graphics = 0;                          /**< Is the version of the GPU. */
        std::uint32_t module_flags = 7;                      /**< Says what kernels may use. */
        std::uint32_t argument_bytes = 2048;                 /**< Limits a kernel's arguments. */
        std::array<std::uint32_t, 3> float_flags{7, 127, 127}; /**< Is of each type. */
        SushiSYCL::LevelZeroBackend::QueueDescription queue; /**< Is the last list's queue. */
        std::vector<std::unique_ptr<FakeEvent>> events;      /**< Holds every event created. */
        std::vector<FakeEvent*> given;  /**< Lists events a list will signal. */
        bool launches_together = true;  /**< Says that the engines run groups at once. */
        bool is_slow = false;           /**< Leaves those unreached until finish(). */
        std::vector<FakeEvent*> waited; /**< Lists events a list waits for. */
        std::uint64_t ticks = 0;        /**< Is the time of the device. */
        std::vector<std::uint64_t> places = std::vector<std::uint64_t>(4096); /**< Holds times. */
        std::size_t next_place = 0;                 /**< Is where the next block starts. */
        std::uint32_t argument_count = 1;           /**< Counts the arguments of a kernel. */
        std::array<std::uint32_t, 3> group_size{};  /**< Is the last size of the groups. */
        std::array<std::uint32_t, 3> group_count{}; /**< Counts the groups of the last launch. */
        std::map<std::uint32_t, std::size_t> arguments; /**< Holds the arguments' sizes. */
        SushiSYCL::LevelZeroBackend::CopyRegion region; /**< Is the last region copied. */
        std::array<std::uint32_t, 2> pitches{};         /**< Holds its two pitches. */
        std::size_t fill_bytes = 0;                     /**< Counts the bytes of the last fill. */
        std::uint32_t memory_imports = 5;               /**< Says which memory it imports. */
        bool has_semaphores = true;                     /**< Says it has their extension. */
        bool runs_lists = true;                         /**< Says it runs filled lists. */
        SushiSYCL::LevelZeroBackend::ListDescription list; /**< Is the last list to fill. */
        const void* imported = nullptr;                    /**< Is the last file or NT handle. */
        SushiSYCL::LevelZeroBackend::SemaphoreDescription semaphore; /**< Is the last import. */
        SushiSYCL::LevelZeroBackend::SemaphoreValue semaphore_value; /**< Is the last use. */

        /// @brief Reaches every event a list was told to signal.
        void finish()
        {
            for (FakeEvent* const event : given)
            {
                event->is_reached = true;
            }
            given.clear();
        }
};

/// @brief Returns the record of the running test.
inline LevelZeroRecord& level_zero_record()
{
    static LevelZeroRecord record;
    return record;
}

/// @brief Writes @p call down and returns how it ends.
inline int answer_level_zero(const char* call)
{
    LevelZeroRecord& record = level_zero_record();
    record.calls.emplace_back(call);
    const auto failure = record.failures.find(call);
    return failure == record.failures.end() ? 0 : failure->second;
}

/// @brief Counts how often @p call was made.
inline std::size_t level_zero_calls_of(std::string_view call)
{
    return static_cast<std::size_t>(std::ranges::count(level_zero_record().calls, call));
}

/// @brief Lets a list signal @p event, at once unless the driver is slow.
inline void signal_later(void* event)
{
    LevelZeroRecord& record = level_zero_record();
    record.given.push_back(static_cast<FakeEvent*>(event));
    if (!record.is_slow)
    {
        record.finish();
    }
}

/// @brief Fills in the functions that tell about the driver and its one GPU.
inline void add_fake_device(SushiSYCL::LevelZeroBackend::LevelZeroApi& api)
{
    using namespace SushiSYCL::LevelZeroBackend;
    static int handle = 0;
    api.init = [](std::uint32_t)
    {
        return answer_level_zero("init");
    };
    api.driver_get = [](std::uint32_t* count, void** drivers)
    {
        *count = 1;
        if (drivers != nullptr)
        {
            drivers[0] = &handle;
        }
        return 0;
    };
    api.driver_get_api_version = [](void*, std::uint32_t* version)
    {
        *version = level_zero_record().api_version;
        return 0;
    };
    api.driver_get_properties = [](void*, DriverProperties* properties)
    {
        properties->version = 0x0106832a;
        return 0;
    };
    api.driver_get_extensions = [](void*, std::uint32_t* count, ExtensionProperties* extensions)
    {
        std::vector<std::string_view> names;
        if (level_zero_record().has_semaphores)
        {
            names.emplace_back(K_SEMAPHORE_EXTENSION);
        }
        if (level_zero_record().runs_lists)
        {
            names.emplace_back(K_LIST_APPEND_EXTENSION);
        }
        *count = static_cast<std::uint32_t>(names.size());
        for (std::size_t place = 0; extensions != nullptr && place < names.size(); ++place)
        {
            std::ranges::copy(names[place], extensions[place].name.begin());
        }
        return 0;
    };
    api.device_get_external_memory = [](void*, ExternalMemoryProperties* properties)
    {
        properties->imports = level_zero_record().memory_imports;
        return 0;
    };
    api.device_get = [](void*, std::uint32_t* count, void** devices)
    {
        *count = 1;
        if (devices != nullptr)
        {
            devices[0] = &handle;
        }
        return 0;
    };
    api.device_get_properties = [](void*, DeviceProperties* properties)
    {
        void* const next = properties->next;
        *properties = level_zero_record().device;
        properties->next = next;
        if (next != nullptr)
        {
            static_cast<DeviceIpVersion*>(next)->version = level_zero_record().graphics;
        }
        return answer_level_zero("device_get_properties");
    };
    api.device_get_pci_properties = [](void*, PciProperties* place)
    {
        place->bus = 0x0b;
        return answer_level_zero("device_get_pci_properties");
    };
    api.device_get_compute_properties = [](void*, DeviceComputeProperties* properties)
    {
        properties->group_items = 512;
        properties->group_sizes = {512, 512, 256};
        properties->group_counts = {1000, 1000, 1000};
        properties->sub_group_size_count = 2;
        properties->sub_group_sizes = {16, 32};
        return 0;
    };
    api.device_get_module_properties = [](void*, DeviceModuleProperties* properties)
    {
        properties->flags = level_zero_record().module_flags;
        properties->float_flags = level_zero_record().float_flags;
        properties->argument_bytes = level_zero_record().argument_bytes;
        return 0;
    };
    api.device_get_memory_properties =
        [](void*, std::uint32_t* count, DeviceMemoryProperties* memories)
    {
        *count = static_cast<std::uint32_t>(level_zero_record().memories.size());
        if (memories != nullptr)
        {
            std::ranges::copy(level_zero_record().memories, memories);
        }
        return 0;
    };
    api.device_get_memory_access = [](void*, DeviceMemoryAccess* access)
    {
        access->shared = K_ACCESS_READ_WRITE;
        return 0;
    };
    api.device_get_cache_properties = [](void*, std::uint32_t* count, DeviceCacheProperties*)
    {
        *count = 0;
        return 0;
    };
    api.device_get_queue_groups = [](void*, std::uint32_t* count, QueueGroupProperties* groups)
    {
        // The first group copies alone, as the blitter of a GPU does.
        *count = 2;
        if (groups != nullptr)
        {
            groups[0].flags = 2;
            groups[1].flags =
                K_GROUP_COMPUTES | (level_zero_record().launches_together ? K_GROUP_COOPERATES : 0);
        }
        return 0;
    };
}

/// @brief Fills in the functions of contexts, events and memory.
inline void add_fake_objects(SushiSYCL::LevelZeroBackend::LevelZeroApi& api)
{
    using namespace SushiSYCL::LevelZeroBackend;
    static int handle = 0;
    api.context_create = [](void*, const ContextDescription*, void** context)
    {
        *context = &handle;
        return answer_level_zero("context_create");
    };
    api.context_destroy = [](void*)
    {
        return answer_level_zero("context_destroy");
    };
    api.event_pool_create =
        [](void*, const EventPoolDescription*, std::uint32_t, void**, void** pool)
    {
        *pool = &handle;
        return answer_level_zero("event_pool_create");
    };
    api.event_pool_destroy = [](void*)
    {
        return answer_level_zero("event_pool_destroy");
    };
    api.event_create = [](void*, const EventDescription*, void** event)
    {
        auto& events = level_zero_record().events;
        events.push_back(std::make_unique<FakeEvent>());
        *event = events.back().get();
        return answer_level_zero("event_create");
    };
    api.event_destroy = [](void*)
    {
        return answer_level_zero("event_destroy");
    };
    api.event_synchronize = [](void*, std::uint64_t)
    {
        level_zero_record().finish();
        return answer_level_zero("event_synchronize");
    };
    api.event_query = [](void* event)
    {
        return static_cast<FakeEvent*>(event)->is_reached ? 0 : 1;
    };
    api.event_reset = [](void* event)
    {
        static_cast<FakeEvent*>(event)->is_reached = false;
        ++static_cast<FakeEvent*>(event)->resets;
        return answer_level_zero("event_reset");
    };
    api.mem_alloc_device = [](void*, const DeviceMemoryDescription* description, std::size_t,
                              std::size_t, void*, void** pointer)
    {
        level_zero_record().imported = description->next;
        *pointer = &handle;
        return answer_level_zero("mem_alloc_device");
    };
    api.mem_alloc_shared = [](void*, const DeviceMemoryDescription*, const HostMemoryDescription*,
                              std::size_t, std::size_t, void*, void** pointer)
    {
        *pointer = &handle;
        return answer_level_zero("mem_alloc_shared");
    };
    api.mem_alloc_host =
        [](void*, const HostMemoryDescription*, std::size_t size, std::size_t, void** pointer)
    {
        LevelZeroRecord& record = level_zero_record();
        *pointer = record.places.data() + record.next_place;
        record.next_place += size / sizeof(std::uint64_t) + 1;
        return answer_level_zero("mem_alloc_host");
    };
    api.mem_free = [](void*, void*)
    {
        return answer_level_zero("mem_free");
    };
}

/// @brief Fills in the functions of command lists.
inline void add_fake_lists(SushiSYCL::LevelZeroBackend::LevelZeroApi& api)
{
    using namespace SushiSYCL::LevelZeroBackend;
    static int handle = 0;
    api.list_create_immediate = [](void*, void*, const QueueDescription* description, void** list)
    {
        level_zero_record().queue = *description;
        *list = &handle;
        return answer_level_zero("list_create_immediate");
    };
    api.list_create = [](void*, void*, const ListDescription* description, void** list)
    {
        level_zero_record().list = *description;
        *list = &handle;
        return answer_level_zero("list_create");
    };
    api.list_close = [](void*)
    {
        return answer_level_zero("list_close");
    };
    api.list_append_lists = [](void*, std::uint32_t, void**, void* signal, std::uint32_t, void**)
    {
        signal_later(signal);
        return answer_level_zero("list_append_lists");
    };
    api.list_destroy = [](void*)
    {
        return answer_level_zero("list_destroy");
    };
    api.list_synchronize = [](void*, std::uint64_t)
    {
        level_zero_record().finish();
        return answer_level_zero("list_synchronize");
    };
    api.list_wait_on_events = [](void*, std::uint32_t, void** events)
    {
        level_zero_record().waited.push_back(static_cast<FakeEvent*>(events[0]));
        return answer_level_zero("list_wait_on_events");
    };
    api.list_signal_event = [](void*, void* event)
    {
        signal_later(event);
        return answer_level_zero("list_signal_event");
    };
    api.list_write_timestamp =
        [](void*, std::uint64_t* destination, void* signal, std::uint32_t, void**)
    {
        *destination = level_zero_record().ticks;
        signal_later(signal);
        return answer_level_zero("list_write_timestamp");
    };
    api.list_copy = [](void*, void*, const void*, std::size_t, void*, std::uint32_t, void**)
    {
        return answer_level_zero("list_copy");
    };
    api.list_copy_region = [](void*, void*, const CopyRegion* region, std::uint32_t to,
                              std::uint32_t, const void*, const CopyRegion*, std::uint32_t from,
                              std::uint32_t, void*, std::uint32_t, void**)
    {
        level_zero_record().region = *region;
        level_zero_record().pitches = {to, from};
        return answer_level_zero("list_copy_region");
    };
    api.list_fill =
        [](void*, void*, const void*, std::size_t, std::size_t size, void*, std::uint32_t, void**)
    {
        level_zero_record().fill_bytes = size;
        return answer_level_zero("list_fill");
    };
    api.list_launch = [](void*, void*, const GroupCount* groups, void*, std::uint32_t, void**)
    {
        level_zero_record().group_count = *groups;
        return answer_level_zero("list_launch");
    };
    api.list_launch_cooperative =
        [](void*, void*, const GroupCount* groups, void*, std::uint32_t, void**)
    {
        level_zero_record().group_count = *groups;
        return answer_level_zero("list_launch_cooperative");
    };
}

/// @brief Fills in the functions of semaphores of another interface.
inline void add_fake_semaphores(SushiSYCL::LevelZeroBackend::LevelZeroApi& api)
{
    using namespace SushiSYCL::LevelZeroBackend;
    static int handle = 0;
    api.device_import_semaphore =
        [](void*, const SemaphoreDescription* description, void** semaphore)
    {
        level_zero_record().semaphore = *description;
        *semaphore = &handle;
        return answer_level_zero("device_import_semaphore");
    };
    api.device_release_semaphore = [](void*)
    {
        return answer_level_zero("device_release_semaphore");
    };
    api.list_wait_semaphore =
        [](void*, std::uint32_t, void**, SemaphoreValue* value, void*, std::uint32_t, void**)
    {
        level_zero_record().semaphore_value = *value;
        return answer_level_zero("list_wait_semaphore");
    };
    api.list_signal_semaphore =
        [](void*, std::uint32_t, void**, SemaphoreValue* value, void*, std::uint32_t, void**)
    {
        level_zero_record().semaphore_value = *value;
        return answer_level_zero("list_signal_semaphore");
    };
}

/// @brief Fills in the functions of modules and kernels.
inline void add_fake_modules(SushiSYCL::LevelZeroBackend::LevelZeroApi& api)
{
    using namespace SushiSYCL::LevelZeroBackend;
    static int handle = 0;
    api.module_create = [](void*, void*, const ModuleDescription*, void** module, void** log)
    {
        const int error = answer_level_zero("module_create");
        *module = error == 0 ? &handle : nullptr;
        *log = &handle;
        return error;
    };
    api.module_destroy = [](void*)
    {
        return answer_level_zero("module_destroy");
    };
    api.log_get_string = [](void*, std::size_t* size, char* text)
    {
        constexpr std::string_view K_LOG = "error: double is not supported";
        *size = K_LOG.size() + 1;
        if (text != nullptr)
        {
            std::memcpy(text, K_LOG.data(), K_LOG.size() + 1);
        }
        return 0;
    };
    api.log_destroy = [](void*)
    {
        return answer_level_zero("log_destroy");
    };
    api.kernel_create = [](void*, const KernelDescription*, void** kernel)
    {
        const int error = answer_level_zero("kernel_create");
        *kernel = error == 0 ? &handle : nullptr;
        return error;
    };
    api.kernel_destroy = [](void*)
    {
        return answer_level_zero("kernel_destroy");
    };
    api.kernel_get_properties = [](void*, KernelProperties* properties)
    {
        properties->argument_count = level_zero_record().argument_count;
        properties->largest_sub_group = 32;
        properties->private_bytes = 48;
        if (auto* const preferred = static_cast<KernelPreferredGroupSize*>(properties->next))
        {
            preferred->multiple = 16;
            static_cast<KernelLargestGroup*>(preferred->next)->items = 512;
        }
        return answer_level_zero("kernel_get_properties");
    };
    api.kernel_suggest_cooperative_groups = [](void*, std::uint32_t* count)
    {
        // The device holds 1,024 work-items of any kernel.
        const auto& size = level_zero_record().group_size;
        *count = 1024 / (size[0] * size[1] * size[2]);
        return answer_level_zero("kernel_suggest_cooperative_groups");
    };
    api.kernel_set_group_size = [](void*, std::uint32_t x, std::uint32_t y, std::uint32_t z)
    {
        level_zero_record().group_size = {x, y, z};
        return answer_level_zero("kernel_set_group_size");
    };
    api.kernel_set_argument = [](void*, std::uint32_t index, std::size_t size, const void*)
    {
        level_zero_record().arguments[index] = size;
        return answer_level_zero("kernel_set_argument");
    };
    api.kernel_set_indirect_access = [](void*, std::uint32_t)
    {
        return answer_level_zero("kernel_set_indirect_access");
    };
}

/// @brief Clears the record and returns the functions that write to it, for one Intel GPU.
inline std::shared_ptr<const SushiSYCL::LevelZeroBackend::LevelZeroApi> fake_level_zero()
{
    level_zero_record() = {};
    auto& device = level_zero_record().device;
    device.kind = SushiSYCL::LevelZeroBackend::K_DEVICE_GPU;
    device.vendor_id = 0x8086;
    device.allocation_bytes = 4096;
    device.timer_frequency = 1'000'000;
    device.timer_bits = 32;
    std::ranges::copy(std::string_view("Test GPU"), device.name.begin());
    auto api = std::make_shared<SushiSYCL::LevelZeroBackend::LevelZeroApi>();
    add_fake_device(*api);
    add_fake_objects(*api);
    add_fake_lists(*api);
    add_fake_modules(*api);
    add_fake_semaphores(*api);
    return api;
}

/// @brief Returns a backend over the fake driver.
inline SushiSYCL::LevelZeroBackend::LevelZeroBackend fake_level_zero_backend()
{
    return SushiSYCL::LevelZeroBackend::LevelZeroBackend(
        [api = fake_level_zero()]
        {
            return SushiSYCL::LevelZeroBackend::LoadedLevelZeroApi{api, {}};
        });
}

/// @brief Returns an open context of the fake driver's GPU.
inline std::unique_ptr<SushiSYCL::Runtime::Context> open_fake_level_zero()
{
    return fake_level_zero_backend().find_platforms().at(0).devices.at(0)->open_context().value();
}
