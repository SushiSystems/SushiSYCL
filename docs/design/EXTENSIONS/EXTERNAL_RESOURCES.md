# External resources

sushiengine renders with Vulkan and simulates with SYCL on one GPU. This page says how SushiSYCL
shares memory and semaphores between the two, so that neither the data nor the order of the work
passes through the host. It covers phase 3's external memory and external semaphores.

## Why semaphores

External memory removes the copy, and the host still waits. sushiruntime ends a run with a blocking
wait before Vulkan may read, which its design measured at 3.6 ms in `chain.wait` on the RTX 3080 Ti
(`docs/design/ENGINE_BACKBONE_REFACTOR/BB_1_VULKAN_INTEROP.md` there). Its phase 2b replaces that
wait with a Vulkan timeline semaphore: SYCL signals `N`, Vulkan waits for `N` on the GPU and signals
`N + 1`, and SYCL waits for `N + 1` before it writes the slot again. SushiSYCL has to offer the
calls that phase uses, or the consumer keeps the wait when it changes toolchain.

## The interface

The names, handle types and overloads are those of `sycl_ext_oneapi_bindless_images`
([specification](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_oneapi_bindless_images.asciidoc)),
so sushiruntime's code compiles unchanged.

| Part | Names |
| --- | --- |
| Memory | `import_external_memory`, `map_external_linear_memory`, `unmap_external_linear_memory`, `release_external_memory`, `supports_importing_handle_type` |
| Semaphores | `import_external_semaphore`, `release_external_semaphore`, and `ext_oneapi_wait_external_semaphore` and `ext_oneapi_signal_external_semaphore` on `queue` and `handler`, with and without a value |
| Aspects | `ext_oneapi_external_memory_import`, `ext_oneapi_external_semaphore_import` |
| Macros | `SUSHISYCL_EXT_EXTERNAL_MEMORY`, `SUSHISYCL_EXT_EXTERNAL_SEMAPHORE` (EXTENSIONS, Solution) |

Mapping memory as an image stays out, with the rest of the extension's images.

## Mapping on `cuda`

| Operation | Driver call |
| --- | --- |
| Import and release memory | `cuImportExternalMemory`, `cuDestroyExternalMemory` |
| Map memory as a pointer | `cuExternalMemoryGetMappedBuffer`; one mapping per import, at the offset and size asked for; `cuMemFree` unmaps it |
| Import and release a semaphore | `cuImportExternalSemaphore`, `cuDestroyExternalSemaphore` |
| Wait and signal | `cuWaitExternalSemaphoresAsync`, `cuSignalExternalSemaphoresAsync` on the queue's stream |

| Handle type | Windows | Linux |
| --- | --- | --- |
| Timeline semaphore | `timeline_win32_nt_handle` | `timeline_fd` |
| Binary semaphore | `win32_nt_handle` | `opaque_fd` |

A timeline wait passes once the semaphore reaches the value or more. A binary wait resets the
semaphore, so each signal serves one wait. `runtime/external_semaphore` declares
`ExternalSemaphoreCapability`, and `Stream` stays as it is. `host` lacks the capability and reports
the aspect absent, which leaves a consumer on its host wait.

## Rulings

**A semaphore operation is a command of an in-order queue.** It runs after everything submitted
before it, joins the held commands of a queue like any command, and records no marker. The extension
leaves a queue that is not in order undefined; SushiSYCL throws `errc::invalid` there.

**A wait or a signal is never skipped after a failure.** A failed queue skips the commands that
follow (RUNTIME, Failures). A skipped signal would leave Vulkan waiting for a value that never
comes, and a skipped wait would leave a binary semaphore signalled. Both are issued, as frees and
mark records are, and the failure is reported at the next drain. A device-fatal failure leaves no
stream to signal from. The program then sees `KernelFault` or `DeviceLost` and signals from the host
with `vkSignalSemaphore`.

**The handle keeps the owner the platform gives it.** On Windows the program closes its NT handle
after the import. On Linux the driver owns the file descriptor once the import succeeds, and the
program owns it when the import fails. SushiSYCL duplicates and closes neither.

**A recorded graph holds no semaphore operation.** The value changes at every launch, so
sushiruntime submits the wait before the graph and the signal after it on the same queue. Recording
one throws `errc::invalid`.

Queue family ownership and image layouts belong to the Vulkan side, which SushiSYCL never sees.

## Tests

Small tests drive the queue rules over a fake capability: order in a held queue, issue after a
failure, refusal on an out-of-order queue. A large test on the RTX 3080 Ti makes a buffer and a
timeline semaphore with Vulkan and hands the slot back and forth 1,000 times without a host wait,
checking the contents at each step. It loads the Vulkan loader at run time through declarations of
its own, as the `cuda` plugin loads the driver, so the repository gains no dependency.
