# gpu_driver

An internal module: the device, context, stream, markers, memory and kernel loader that the backends
`cuda`, `hip` and `level_zero` share. The logic is written once, over the interfaces that `GpuDriver`
holds, and a backend whose driver has other objects closes the gap behind them.

| Header | Holds |
| --- | --- |
| `gpu_device.hpp` | `GpuDevice`, which answers from facts and opens a context over a `GpuDriver` |
| `gpu_traits.hpp` | `GpuTraits`, what a driver tells about a GPU, and `gpu_facts()`, the answers that follow |
| `gpu_driver.hpp` | `GpuDriver`, one object per interface for one open device |
| `stream_calls.hpp`, `event_calls.hpp`, `memory_calls.hpp`, `module_calls.hpp` | The interfaces every device has an object for; `command_calls.hpp` is the part of the first that gives work |
| `ordered_memory_calls.hpp`, `cooperative_calls.hpp`, `external_semaphore_calls.hpp`, `peer_calls.hpp` | The interfaces of what only some devices do |
| `driver_graph.hpp` | `DriverGraph`, a graph of the commands the drivers know |
| `graph_calls.hpp` | `GraphCalls`, which builds such a graph, and `BuiltGraph`, which a stream launches |
| `node_graph_calls.hpp` | `NodeGraphCalls`, for the drivers that take a graph node by node |
| `driver_handles.hpp` | One type per kind of handle, so that a stream is never passed as an event |

A backend writes one class per interface, puts their objects into a `GpuDriver` and lists `GpuDevice`
objects that open it. An interface the device has nothing for stays null, and the context then lacks
the capability that goes with it. Every call enters the device itself, so the shared code never asks
which device is current. It logs a failure with the driver's words; the shared code returns the
status.

## What a device answers

`gpu_facts()` turns the `GpuTraits` into facts once, when the backend lists its devices. A trait the
driver does not tell stays empty, and the aspect that belongs to it is then absent. An answer that
changes while the program runs, such as the free memory, is a `LiveAnswers` entry of `GpuDevice`: a
function asked at every question, before the facts.

## How work runs

- **A launch** becomes groups (`launch_groups`). Groups the device does not take and a kernel object
  of another size than the kernel takes are refused with one `ERROR` line.
- **A launch whose groups wait for each other** is offered where the driver can run all groups at
  once (`CooperativeCalls`). The driver says how many groups of a size that is.
- **A strided copy** is one copy of rows per slice, or one for all slices where the rows of a slice
  lie side by side. Rows further apart than 2 GiB are copied one by one.
- **A marker** is an event of the driver. The driver tells only the time between two events, so
  `EventClock` records a reference event on an idle stream, reads the host's clock around it, and
  gives it to every timed marker recorded in the next second.
- **USM** comes from the driver, which aligns to at least 64 bytes. A larger alignment is found
  inside a larger block. A context frees what is left when it ends.
- **Ordered memory** is offered where the device has memory pools (`OrderedMemoryCalls`).
- **A graph** is offered where the driver has a `GraphCalls`. `lowered_graph`
  turns the runtime's graph into a `DriverGraph`, in which a command the driver takes in parts is a
  chain of nodes and a command without work an empty one.
- **An image** is loaded once per context, at the first kernel asked of it. The loader tries the
  codes the backend names, in order, as long as the device refuses them as unfit.

## Graphs of nodes

CUDA and HIP take a graph node by node. `NodeGraph` adds the nodes through `NodeGraphCalls`,
prepares the graph for launches once and updates it in place. An update skips the nodes that stay
equal and asks for each of the others whether the driver can change it, before it changes the first.
When one cannot, it returns `Status::Unsupported`, nothing has changed, and the runtime builds a new
graph. Level Zero has no nodes and implements `GraphCalls` itself.

The module depends on `backend_interface`, `device_image`, `device_info`, `external_resources`,
`graph`, `group_progress`, `kernel_slots`, `launch_groups`, `peer_access` and `status`, and its
sources on `allocation_table`, `device_architecture`, `intel_device_info`, `logging`,
`matrix_products`, `target_contract` and `usm`.

The tests are in `tests/backend/gpu_driver/`, over a driver that records its calls.
