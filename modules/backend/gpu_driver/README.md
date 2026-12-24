# gpu_driver

An internal module: the device, context, stream, markers, memory and kernel loader that the backends
`cuda`, `hip` and `level_zero` share. The logic is written once, over the abstract class
`GpuDriver`, and a backend whose driver has other objects closes the gap behind that class.

| Header | Holds |
| --- | --- |
| `gpu_device.hpp` | `GpuDevice`, which answers from facts and opens a context over a `GpuDriver` |
| `gpu_traits.hpp` | `GpuTraits`, what a driver tells about a GPU, and `gpu_facts()`, the answers that follow |
| `gpu_driver.hpp` | `GpuDriver`, every call the shared logic makes |
| `stream_calls.hpp`, `cooperative_calls.hpp`, `event_calls.hpp`, `memory_calls.hpp`, `module_calls.hpp` | Its five parts, one per user |
| `driver_handles.hpp` | One type per kind of handle, so that a stream is never passed as an event |
| `driver_status.hpp` | What an error number of CUDA or HIP means; HIP numbers its errors as CUDA does |

A backend writes a class that implements `GpuDriver`, and lists `GpuDevice` objects that open it.
Every call of the class enters the device itself, so the shared code never asks which device is
current. The class logs a failed call with the driver's words; the shared code returns the status.

## What a device answers

`gpu_facts()` turns the `GpuTraits` into facts once, when the backend lists its devices. A trait the
driver does not tell stays empty, and the aspect that belongs to it is then absent. An answer that
changes while the program runs, such as the free memory, is a `LiveAnswers` entry of `GpuDevice`: a
function asked at every question, before the facts.

## How work runs

- **A launch** becomes groups (`launch_groups`). Groups the device does not take and a kernel object
  of another size than the kernel takes are refused with one `ERROR` line.
- **A launch whose groups wait for each other** is offered where the driver can run all groups at
  once (`has_cooperative_launch`). The driver says how many groups of a size that is.
- **A strided copy** is one copy of rows per slice, or one for all slices where the rows of a slice
  lie side by side. Rows further apart than 2 GiB are copied one by one.
- **A marker** is an event of the driver. The driver tells only the time between two events, so
  `EventClock` records a reference event on an idle stream, reads the host's clock around it, and
  gives it to every timed marker recorded in the next second.
- **USM** comes from the driver, which aligns to at least 64 bytes. A larger alignment is found
  inside a larger block. A context frees what is left when it ends.
- **Ordered memory** is offered where the device has memory pools.
- **An image** is loaded once per context, at the first kernel asked of it. The loader tries the
  codes the backend names, in order, as long as the device refuses them as unfit.

The module depends on `backend_interface`, `device_image`, `device_info`, `group_progress`,
`launch_groups` and `status`, and its sources on `allocation_table`, `device_architecture`,
`intel_device_info`, `logging`, `matrix_products`, `target_contract` and `usm`.

The tests are in `tests/backend/gpu_driver/`, over a driver that records its calls.
