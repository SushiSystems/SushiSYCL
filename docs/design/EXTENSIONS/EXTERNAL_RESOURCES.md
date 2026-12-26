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

Three points of the interface are settled here:

- `map_external_linear_memory` takes the memory, the offset and then the size. The text of the
  specification has the last two the other way round; the header of intel/llvm and sushiruntime's
  call have the offset first, and both are `uint64_t`, so a compiler would not notice the
  difference.
- `supports_importing_handle_type` takes memory handles alone, as in the specification of
  2026-07-26. A program asks for semaphores by the aspect, and an import of a kind the device does
  not list throws `errc::feature_not_supported`.
- A semaphore that counts takes a value and a binary one takes none. The other combination throws
  `errc::invalid`, because a forgotten value would otherwise wait for 0 and pass at once.

`<sycl/ext/oneapi/bindless_images.hpp>` brings these names. `<sycl/sycl.hpp>` leaves them out, since
no kernel needs them and every source would parse them.

A consumer that reads `SYCL_EXT_ONEAPI_BINDLESS_IMAGES` before it includes that header sees no
support here and has to test the two macros of the table as well.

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
semaphore, so each signal serves one wait. `runtime/external_resources` declares
`ExternalSemaphoreCapability`, and `Stream` stays as it is. `host` lacks the capability and reports
the aspect absent, which leaves a consumer on its host wait. A driver says with
`CU_DEVICE_ATTRIBUTE_TIMELINE_SEMAPHORE_INTEROP_SUPPORTED` whether timelines work; without it the
device lists the binary kinds alone.

## Mapping on `hip`

The calls and their structures mirror those of `cuda`, so `backend/cuda_interface` makes them for
both. Memory works on Windows and Linux. Semaphores are where AMD's driver differs
from its header:

| Platform | What the driver does | What `hip` lists |
| --- | --- | --- |
| Linux | The released runtime stops the process at an import; the development branch imports and does not finish the queue's wait and signal | Nothing, and the aspect is absent |
| Windows | Binary NT handles and Direct3D 12 fences are passed on as NT handles; the kind for a timeline is not | Binary NT handles |

A consumer that orders its work with timelines therefore keeps its host wait on an AMD GPU. The
table was read from the sources of AMD's runtime on 2026-12-24 and is run on no machine yet.

## Mapping on `level_zero`

| Operation | Driver call |
| --- | --- |
| Import memory | `zeMemAllocDevice` with the handle chained to the description: the import is an allocation |
| Map a part | The address of the allocation and the offset, checked against its size |
| Release memory | `zeMemFree`; ending a mapping does nothing |
| Semaphores | `zeDeviceImportExternalSemaphoreExt`, and `zeCommandListAppendWaitExternalSemaphoreExt` and its twin for a signal on the queue's command list |

`zeDeviceGetExternalMemoryProperties` says whether the device takes the platform's handles to
memory. Semaphores are listed when the driver names the extension `ZE_extension_external_semaphores`
and the loader has its functions, which came with version 1.12 of the interface; the plugin looks
each one up, so an older loader costs the semaphores alone.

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
program owns it when the import fails. SushiSYCL duplicates and closes neither. Intel's driver on
Linux breaks the second half for semaphores: it closes the descriptor even when the import fails.

**A signal is followed by no call that pushes it out.** Windows may gather a stream's commands before
the GPU gets them (BACKENDS, On Windows), and NVIDIA's documentation names no rule for a signal that only
Vulkan waits for. On the RTX 3080 Ti with driver 621.47 one signal with no CUDA call after it reached Vulkan,
so the plugin adds no `cuStreamQuery`.

**A dedicated allocation of Vulkan is imported like any other.** CUDA has a flag for one and the
extension's descriptor has no field to carry it. On the same machine both kinds held what the other
side wrote, without the flag.

**A recorded graph holds no semaphore operation.** The value changes at every launch, so
sushiruntime submits the wait before the graph and the signal after it on the same queue. Recording
one throws `errc::invalid`.

Queue family ownership and image layouts belong to the Vulkan side, which SushiSYCL never sees.

## Tests

Small tests drive the queue rules over a fake capability: order in a held queue, issue after a
failure, refusal on an out-of-order queue. Nine large tests in `tests/umbrella/spec_headers` use one GPU
from both sides: Vulkan and the queue read each other's buffer, plain and dedicated, and hand it over
1,000 times on a timeline without a host wait, checking the contents at each step. They load the Vulkan
loader at run time through declarations of their own, as the `cuda` plugin loads the driver, so the
repository gains no dependency.

All nine passed on the RTX 3080 Ti under Windows on 2026-12-26. No AMD or Intel GPU has run them, and
no Linux machine with a GPU has.
