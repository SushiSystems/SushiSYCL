/**************************************************************************/
/* vulkan_declarations.hpp                                                */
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
 * @file vulkan_declarations.hpp
 * @brief Declares the part of Vulkan 1.2 the sharing tests call.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>

/// @brief Mirrors the types of the Vulkan API, so the tests need none of its headers.
namespace VulkanInterop::Vulkan
{
    struct InstanceObject;
    struct PhysicalDeviceObject;
    struct DeviceObject;
    struct QueueObject;
    struct CommandBufferObject;

    using Instance = InstanceObject*;             /**< Is a `VkInstance`. */
    using PhysicalDevice = PhysicalDeviceObject*; /**< Is a `VkPhysicalDevice`. */
    using Device = DeviceObject*;                 /**< Is a `VkDevice`. */
    using Queue = QueueObject*;                   /**< Is a `VkQueue`. */
    using CommandBuffer = CommandBufferObject*;   /**< Is a `VkCommandBuffer`. */

    /// @brief Is a `VkBuffer`; zero names none.
    enum class Buffer : std::uint64_t
    {
    };

    /// @brief Is a `VkDeviceMemory`; zero names none.
    enum class DeviceMemory : std::uint64_t
    {
    };

    /// @brief Is a `VkSemaphore`; zero names none.
    enum class Semaphore : std::uint64_t
    {
    };

    /// @brief Is a `VkCommandPool`; zero names none.
    enum class CommandPool : std::uint64_t
    {
    };

    /// @brief Holds the answers the tests tell apart; every other one is a failure.
    enum class Result : std::int32_t
    {
        Success = 0, /**< Is `VK_SUCCESS`. */
        Timeout = 2, /**< Is `VK_TIMEOUT`. */
    };

    /// @brief Names a structure in its first field.
    enum class StructureType : std::int32_t
    {
        ApplicationInfo = 0,                            /**< `Application`. */
        InstanceCreateInfo = 1,                         /**< `InstanceRequest`. */
        DeviceQueueCreateInfo = 2,                      /**< `QueueRequest`. */
        DeviceCreateInfo = 3,                           /**< `DeviceRequest`. */
        SubmitInfo = 4,                                 /**< `Submission`. */
        MemoryAllocateInfo = 5,                         /**< `MemoryRequest`. */
        SemaphoreCreateInfo = 9,                        /**< `SemaphoreRequest`. */
        BufferCreateInfo = 12,                          /**< `BufferRequest`. */
        CommandPoolCreateInfo = 39,                     /**< `CommandPoolRequest`. */
        CommandBufferAllocateInfo = 40,                 /**< `CommandBufferRequest`. */
        CommandBufferBeginInfo = 42,                    /**< `Recording`. */
        BufferMemoryBarrier = 44,                       /**< `BufferBarrier`. */
        MemoryBarrier = 46,                             /**< `MemoryBarrier`. */
        PhysicalDeviceProperties2 = 1000059001,         /**< `DeviceProperties`. */
        PhysicalDeviceIdProperties = 1000071004,        /**< `DeviceIdentity`. */
        ExternalMemoryBufferCreateInfo = 1000072000,    /**< `SharedBuffer`. */
        ExportMemoryAllocateInfo = 1000072002,          /**< `SharedMemory`. */
        ExportSemaphoreCreateInfo = 1000077000,         /**< `SharedSemaphore`. */
        MemoryDedicatedAllocateInfo = 1000127001,       /**< `DedicatedMemory`. */
        PhysicalDeviceTimelineSemaphores = 1000207000,  /**< `TimelineFeature`. */
        SemaphoreTypeCreateInfo = 1000207002,           /**< `SemaphoreKind`. */
        TimelineSemaphoreSubmitInfo = 1000207003,       /**< `TimelineValues`. */
        SemaphoreWaitInfo = 1000207004,                 /**< `SemaphoreWait`. */
    };

    inline constexpr std::uint32_t K_VERSION_1_2 = (1U << 22U) | (2U << 12U);

    inline constexpr std::uint32_t K_QUEUE_GRAPHICS = 0x1; /**< Draws, and copies as well. */
    inline constexpr std::uint32_t K_QUEUE_COMPUTE = 0x2;  /**< Computes, and copies as well. */

    inline constexpr std::uint32_t K_BUFFER_TRANSFER_SOURCE = 0x1;      /**< Is copied from. */
    inline constexpr std::uint32_t K_BUFFER_TRANSFER_DESTINATION = 0x2; /**< Is written to. */

    inline constexpr std::uint32_t K_MEMORY_DEVICE_LOCAL = 0x1;  /**< Lies on the GPU. */
    inline constexpr std::uint32_t K_MEMORY_HOST_VISIBLE = 0x2;  /**< Can be mapped. */
    inline constexpr std::uint32_t K_MEMORY_HOST_COHERENT = 0x4; /**< Needs no flush. */

    inline constexpr std::uint32_t K_STAGE_TRANSFER = 0x1000;      /**< Copies and fills. */
    inline constexpr std::uint32_t K_STAGE_HOST = 0x4000;          /**< Is the program itself. */
    inline constexpr std::uint32_t K_STAGE_ALL_COMMANDS = 0x10000; /**< Is every stage. */

    inline constexpr std::uint32_t K_ACCESS_TRANSFER_READ = 0x800;   /**< Reads in a copy. */
    inline constexpr std::uint32_t K_ACCESS_TRANSFER_WRITE = 0x1000; /**< Writes in one. */
    inline constexpr std::uint32_t K_ACCESS_HOST_READ = 0x2000;      /**< Reads on the host. */

    /// @brief Names whoever owns a buffer outside of Vulkan, `VK_QUEUE_FAMILY_EXTERNAL`.
    inline constexpr std::uint32_t K_FAMILY_EXTERNAL = ~1U;

    /// @brief Is `VkApplicationInfo`.
    struct Application
    {
            StructureType type = StructureType::ApplicationInfo; /**< Names the structure. */
            const void* next = nullptr;                          /**< Points to no more. */
            const char* name = nullptr;                          /**< Names the program. */
            std::uint32_t version = 0;                           /**< Is the program's. */
            const char* engine = nullptr;                        /**< Names its engine. */
            std::uint32_t engine_version = 0;                    /**< Is the engine's. */
            std::uint32_t api_version = K_VERSION_1_2;           /**< Is the one it needs. */
    };

    /// @brief Is `VkInstanceCreateInfo`.
    struct InstanceRequest
    {
            StructureType type = StructureType::InstanceCreateInfo; /**< Names the structure. */
            const void* next = nullptr;                             /**< Points to no more. */
            std::uint32_t flags = 0;                                /**< Is always zero. */
            const Application* application = nullptr;               /**< Describes the program. */
            std::uint32_t layer_count = 0;                          /**< Counts the layers. */
            const char* const* layers = nullptr;                    /**< Names them. */
            std::uint32_t extension_count = 0;                      /**< Counts the extensions. */
            const char* const* extensions = nullptr;                /**< Names them. */
    };

    /// @brief Is `VkPhysicalDeviceIDProperties`.
    struct DeviceIdentity
    {
            StructureType type = StructureType::PhysicalDeviceIdProperties; /**< Names it. */
            void* next = nullptr;            /**< Points to no more. */
            unsigned char device_uuid[16]{}; /**< Names the GPU. */
            unsigned char driver_uuid[16]{}; /**< Names the driver. */
            unsigned char device_luid[8]{};  /**< Names the GPU to Windows. */
            std::uint32_t node_mask = 0;     /**< Belongs to the name for Windows. */
            std::uint32_t has_luid = 0;      /**< Says whether there is one. */
    };

    /// @brief Is `VkPhysicalDeviceProperties2`, whose own 824 bytes no test reads.
    struct DeviceProperties
    {
            StructureType type = StructureType::PhysicalDeviceProperties2; /**< Names it. */
            void* next = nullptr;                          /**< Points to what is asked too. */
            alignas(8) unsigned char properties[1024]{};   /**< Has room for the fields. */
    };

    /// @brief Is `VkQueueFamilyProperties`.
    struct QueueFamily
    {
            std::uint32_t flags;             /**< Says what its queues do. */
            std::uint32_t queue_count;       /**< Counts them. */
            std::uint32_t timestamp_bits;    /**< Tells how long a time stamp is. */
            std::uint32_t copied_extents[3]; /**< Is the unit of an image copy. */
    };

    /// @brief Is `VkPhysicalDeviceTimelineSemaphoreFeatures`.
    struct TimelineFeature
    {
            StructureType type = StructureType::PhysicalDeviceTimelineSemaphores; /**< Names it. */
            void* next = nullptr;           /**< Points to no more. */
            std::uint32_t is_wanted = 1;    /**< Turns semaphores that count on. */
    };

    /// @brief Is `VkDeviceQueueCreateInfo`.
    struct QueueRequest
    {
            StructureType type = StructureType::DeviceQueueCreateInfo; /**< Names the structure. */
            const void* next = nullptr;                                /**< Points to no more. */
            std::uint32_t flags = 0;                                   /**< Is always zero. */
            std::uint32_t family = 0;                                  /**< Is their family. */
            std::uint32_t count = 1;                                   /**< Counts the queues. */
            const float* priorities = nullptr;                         /**< Holds one each. */
    };

    /// @brief Is `VkDeviceCreateInfo`.
    struct DeviceRequest
    {
            StructureType type = StructureType::DeviceCreateInfo; /**< Names the structure. */
            const void* next = nullptr;                           /**< Points to a feature. */
            std::uint32_t flags = 0;                              /**< Is always zero. */
            std::uint32_t queue_request_count = 1;                /**< Counts the requests. */
            const QueueRequest* queue_requests = nullptr;         /**< Describes the queues. */
            std::uint32_t layer_count = 0;                        /**< Is not used any more. */
            const char* const* layers = nullptr;                  /**< Is not used any more. */
            std::uint32_t extension_count = 0;                    /**< Counts the extensions. */
            const char* const* extensions = nullptr;              /**< Names them. */
            const void* features = nullptr;                       /**< Asks for no old feature. */
    };

    /// @brief Is `VkMemoryType`.
    struct MemoryType
    {
            std::uint32_t flags; /**< Says what the memory can do. */
            std::uint32_t heap;  /**< Is the heap it comes from. */
    };

    /// @brief Is `VkMemoryHeap`.
    struct MemoryHeap
    {
            std::uint64_t size;  /**< Counts its bytes. */
            std::uint32_t flags; /**< Says whether it lies on the GPU. */
    };

    /// @brief Is `VkPhysicalDeviceMemoryProperties`.
    struct MemoryProperties
    {
            std::uint32_t type_count = 0; /**< Counts the types. */
            MemoryType types[32]{};       /**< Lists them. */
            std::uint32_t heap_count = 0; /**< Counts the heaps. */
            MemoryHeap heaps[16]{};       /**< Lists them. */
    };

    /// @brief Is `VkExternalMemoryBufferCreateInfo`.
    struct SharedBuffer
    {
            StructureType type = StructureType::ExternalMemoryBufferCreateInfo; /**< Names it. */
            const void* next = nullptr;     /**< Points to no more. */
            std::uint32_t handle_kinds = 0; /**< Says what handle its memory gets. */
    };

    /// @brief Is `VkBufferCreateInfo`.
    struct BufferRequest
    {
            StructureType type = StructureType::BufferCreateInfo; /**< Names the structure. */
            const void* next = nullptr;                           /**< Points to a sharing. */
            std::uint32_t flags = 0;                              /**< Is always zero. */
            std::uint64_t size = 0;                               /**< Counts the bytes. */
            std::uint32_t usage = 0;                              /**< Says what it is for. */
            std::int32_t sharing_mode = 0;                        /**< Is one family at a time. */
            std::uint32_t family_count = 0;                       /**< Counts no family. */
            const std::uint32_t* families = nullptr;              /**< Names none. */
    };

    /// @brief Is `VkMemoryRequirements`.
    struct MemoryNeeds
    {
            std::uint64_t size = 0;      /**< Counts the bytes. */
            std::uint64_t alignment = 0; /**< Is what the offset is a multiple of. */
            std::uint32_t types = 0;     /**< Has a bit for each type that fits. */
    };

    /// @brief Is `VkMemoryDedicatedAllocateInfo`.
    struct DedicatedMemory
    {
            StructureType type = StructureType::MemoryDedicatedAllocateInfo; /**< Names it. */
            const void* next = nullptr; /**< Points to no more. */
            std::uint64_t image = 0;    /**< Names no image. */
            Buffer buffer{};            /**< Is the one buffer it serves. */
    };

    /// @brief Is `VkExportMemoryAllocateInfo`.
    struct SharedMemory
    {
            StructureType type = StructureType::ExportMemoryAllocateInfo; /**< Names it. */
            const void* next = nullptr;     /**< Points to its one buffer, if it has one. */
            std::uint32_t handle_kinds = 0; /**< Says what handle it gets. */
    };

    /// @brief Is `VkMemoryAllocateInfo`.
    struct MemoryRequest
    {
            StructureType type = StructureType::MemoryAllocateInfo; /**< Names the structure. */
            const void* next = nullptr;                             /**< Points to a sharing. */
            std::uint64_t size = 0;                                 /**< Counts the bytes. */
            std::uint32_t memory_type = 0;                          /**< Is the type's place. */
    };

    /// @brief Is `VkSemaphoreTypeCreateInfo`.
    struct SemaphoreKind
    {
            StructureType type = StructureType::SemaphoreTypeCreateInfo; /**< Names it. */
            const void* next = nullptr;      /**< Points to a sharing. */
            std::int32_t counts = 0;         /**< Is 1 for a semaphore that counts. */
            std::uint64_t first_value = 0;   /**< Is where it starts. */
    };

    /// @brief Is `VkExportSemaphoreCreateInfo`.
    struct SharedSemaphore
    {
            StructureType type = StructureType::ExportSemaphoreCreateInfo; /**< Names it. */
            const void* next = nullptr;     /**< Points to no more. */
            std::uint32_t handle_kinds = 0; /**< Says what handle it gets. */
    };

    /// @brief Is `VkSemaphoreCreateInfo`.
    struct SemaphoreRequest
    {
            StructureType type = StructureType::SemaphoreCreateInfo; /**< Names the structure. */
            const void* next = nullptr;                              /**< Points to its kind. */
            std::uint32_t flags = 0;                                 /**< Is always zero. */
    };

    /// @brief Is `VkSemaphoreWaitInfo`.
    struct SemaphoreWait
    {
            StructureType type = StructureType::SemaphoreWaitInfo; /**< Names the structure. */
            const void* next = nullptr;                            /**< Points to no more. */
            std::uint32_t flags = 0;                               /**< Waits for all of them. */
            std::uint32_t count = 1;                               /**< Counts the semaphores. */
            const Semaphore* semaphores = nullptr;                 /**< Names them. */
            const std::uint64_t* values = nullptr;                 /**< Holds a value for each. */
    };

    /// @brief Is `VkCommandPoolCreateInfo`.
    struct CommandPoolRequest
    {
            StructureType type = StructureType::CommandPoolCreateInfo; /**< Names the structure. */
            const void* next = nullptr;                                /**< Points to no more. */
            std::uint32_t flags = 0;                                   /**< Keeps its buffers. */
            std::uint32_t family = 0;                                  /**< Is the queue's. */
    };

    /// @brief Is `VkCommandBufferAllocateInfo`.
    struct CommandBufferRequest
    {
            StructureType type = StructureType::CommandBufferAllocateInfo; /**< Names it. */
            const void* next = nullptr; /**< Points to no more. */
            CommandPool pool{};         /**< Is the pool they come from. */
            std::int32_t level = 0;     /**< Is the level a queue takes. */
            std::uint32_t count = 1;    /**< Counts them. */
    };

    /// @brief Is `VkCommandBufferBeginInfo`.
    struct Recording
    {
            StructureType type = StructureType::CommandBufferBeginInfo; /**< Names it. */
            const void* next = nullptr;        /**< Points to no more. */
            std::uint32_t flags = 0x1;         /**< Is submitted once. */
            const void* inheritance = nullptr; /**< Is for a buffer in another. */
    };

    /// @brief Is `VkMemoryBarrier`.
    struct MemoryBarrier
    {
            StructureType type = StructureType::MemoryBarrier; /**< Names the structure. */
            const void* next = nullptr;                        /**< Points to no more. */
            std::uint32_t before = 0;                          /**< Is what ends first. */
            std::uint32_t after = 0;                           /**< Is what then sees it. */
    };

    /// @brief Is `VkBufferMemoryBarrier`.
    struct BufferBarrier
    {
            StructureType type = StructureType::BufferMemoryBarrier; /**< Names the structure. */
            const void* next = nullptr;                              /**< Points to no more. */
            std::uint32_t before = 0;                                /**< Is what ends first. */
            std::uint32_t after = 0;                                 /**< Is what then sees it. */
            std::uint32_t from_family = 0;                           /**< Gives the buffer up. */
            std::uint32_t to_family = 0;                             /**< Takes it over. */
            Buffer buffer{};                                         /**< Is the buffer. */
            std::uint64_t offset = 0;                                /**< Is where it begins. */
            std::uint64_t size = ~std::uint64_t{0};                  /**< Reaches its end. */
    };

    /// @brief Is `VkBufferCopy`.
    struct CopiedPart
    {
            std::uint64_t from_offset; /**< Is where it is read. */
            std::uint64_t to_offset;   /**< Is where it goes. */
            std::uint64_t size;        /**< Counts its bytes. */
    };

    /// @brief Is `VkTimelineSemaphoreSubmitInfo`.
    struct TimelineValues
    {
            StructureType type = StructureType::TimelineSemaphoreSubmitInfo; /**< Names it. */
            const void* next = nullptr;                   /**< Points to no more. */
            std::uint32_t wait_count = 0;                 /**< Counts the values waited for. */
            const std::uint64_t* wait_values = nullptr;   /**< Holds them. */
            std::uint32_t signal_count = 0;               /**< Counts the values signalled. */
            const std::uint64_t* signal_values = nullptr; /**< Holds them. */
    };

    /// @brief Is `VkSubmitInfo`.
    struct Submission
    {
            StructureType type = StructureType::SubmitInfo; /**< Names the structure. */
            const void* next = nullptr;                     /**< Points to the values. */
            std::uint32_t wait_count = 0;                   /**< Counts what is waited for. */
            const Semaphore* waits = nullptr;               /**< Names them. */
            const std::uint32_t* wait_stages = nullptr;     /**< Says which stages wait. */
            std::uint32_t command_buffer_count = 0;         /**< Counts the buffers. */
            const CommandBuffer* command_buffers = nullptr; /**< Names them. */
            std::uint32_t signal_count = 0;                 /**< Counts what is signalled. */
            const Semaphore* signals = nullptr;             /**< Names them. */
    };
} // namespace VulkanInterop::Vulkan
