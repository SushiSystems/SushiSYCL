# imported_resources

Memory and semaphores of Vulkan in a SYCL queue, without a copy and without a wait on
the host. The names are those of the oneAPI extension for bindless images, in
`sycl::ext::oneapi::experimental`; its images are left out. A program includes
`<sycl/ext/oneapi/bindless_images.hpp>`.

| Header | Holds |
| --- | --- |
| `external_memory_functions.hpp` | `supports_importing_handle_type`, `import_external_memory`, `map_external_linear_memory`, `unmap_external_linear_memory`, `release_external_memory` |
| `external_semaphore_functions.hpp` | `import_external_semaphore`, `release_external_semaphore` |
| `resource_macros.hpp` | `SUSHISYCL_EXT_EXTERNAL_MEMORY` and `SUSHISYCL_EXT_EXTERNAL_SEMAPHORE`, which `<sycl/sycl.hpp>` defines too |
| `semaphore_members.hpp` | `ext_oneapi_wait_external_semaphore` and `ext_oneapi_signal_external_semaphore` of `queue` and `handler` |
| `external_mem_handle_type.hpp`, `external_semaphore_handle_type.hpp` | The kinds of handles, and which semaphores count |
| `resource_handles.hpp` | `resource_fd`, `resource_win32_handle`, `resource_win32_name` |
| `external_mem_descriptor.hpp`, `external_semaphore_descriptor.hpp` | What a program tells about the object |
| `external_mem.hpp`, `external_semaphore.hpp` | The names of what was imported |
| `resource_request.hpp`, `resource_access.hpp`, `resource_device.hpp` | The request, the exported functions behind it, and the device it is for |

```cpp
namespace experimental = sycl::ext::oneapi::experimental;

const experimental::external_mem memory = experimental::import_external_memory(
    experimental::external_mem_descriptor<experimental::resource_win32_handle>{
        {memory_handle}, experimental::external_mem_handle_type::win32_nt_handle, size},
    queue);
void* const vertices = experimental::map_external_linear_memory(memory, 0, size, queue);

const experimental::external_semaphore turn = experimental::import_external_semaphore(
    experimental::external_semaphore_descriptor<experimental::resource_win32_handle>{
        {semaphore_handle}, experimental::external_semaphore_handle_type::timeline_win32_nt_handle},
    queue);
queue.ext_oneapi_wait_external_semaphore(turn, frame);
queue.memset(vertices, 0, size);
queue.ext_oneapi_signal_external_semaphore(turn, frame + 1);
```

## Handles

An NT handle stays the program's, which may close it after the import. A file descriptor belongs to
the driver once the import has succeeded, and to the program when it throws. The mapped address is
device USM until `unmap_external_linear_memory`. `sycl::free` does not take it.

| At the call | Throws |
| --- | --- |
| A handle type the device does not take, or a device that imports nothing | `errc::feature_not_supported` |
| A handle type that does not fit the resource, as `opaque_fd` with `resource_win32_handle` | `errc::invalid` |
| Memory or a mapping of 0 bytes, or a device outside the context | `errc::invalid` |
| A value for a binary semaphore, or none for one that counts | `errc::invalid` |
| A wait or a signal in an out-of-order queue | `errc::invalid` |

A wait and a signal are given to the device after a failure of the queue too, so that the other
interface does not wait for ever.

## Which device takes what

| Backend | Memory | Semaphores |
| --- | --- | --- |
| `cuda` | `win32_nt_handle` on Windows, `opaque_fd` on Linux | The same, and `timeline_win32_nt_handle` or `timeline_fd` where the driver has timelines |
| `hip` | As `cuda` | `win32_nt_handle` on Windows, none on Linux |
| `level_zero` | The same, where the driver takes them | The binary and the timeline kind of the platform, where the driver has the extension |
| `host` | None | None |

No backend lists the handles of Direct3D or `dma_buf` yet; their names are there because the
extension declares them.

A program asks with `aspect::ext_oneapi_external_memory_import`,
`aspect::ext_oneapi_external_semaphore_import` and `supports_importing_handle_type`.

The module depends on `devices`, `events`, `exceptions`, `queues`, `status` and `version`, and its
source on `backend_interface`, `device_info`, `external_resources`, `library_boundary` and
`runtime_root`. The tests are in `tests/extension/imported_resources/`.
