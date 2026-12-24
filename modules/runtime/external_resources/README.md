# external_resources

An internal module: what a backend offers to share memory and semaphores with another interface of
the GPU, such as Vulkan.

| Header | Holds |
| --- | --- |
| `external_resource.hpp` | `ExternalResource`, the handle, the name or the file descriptor of a shared object |
| `external_memory_kind.hpp`, `external_semaphore_kind.hpp` | The kinds of handles, with the numbers of the SYCL extension |
| `external_memory.hpp` | `ExternalMemoryCapability`: import, map, unmap, release |
| `external_semaphore.hpp` | `ExternalSemaphoreCapability`: import, release, and a wait and a signal in a stream |
| `semaphore_commands.hpp` | `SemaphoreWaitCommand` and `SemaphoreSignalCommand`, which a queue also gives after a failure |
| `external_resource_queries.hpp` | The kinds a device imports, and the two aspects |

A backend that can do it returns the capability from its context, and lists the kinds it takes among
the answers of its device. `modules/extension/imported_resources/` offers both to a program.

The module depends on `backend_interface`, `device_info` and `status`. The tests are in
`tests/runtime/external_resources/`.
