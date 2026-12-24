# queues

`sycl::queue` and `sycl::handler`: how a program gives commands.

| Header | Holds |
| --- | --- |
| `queue.hpp` | `sycl::queue`, with its shortcuts for kernels, copies and fills |
| `handler.hpp` | `sycl::handler`, which takes the one command of a command group |
| `graph_state.hpp` | The names of the graphs a queue launches |
| `queue_properties.hpp` | `property::queue::in_order` and `property::queue::enable_profiling` |
| `queue_commands.hpp` | `QueueCommands`, which gives one command and returns its event |
| `command_slot.hpp` | `CommandSlot`, where a command group keeps its command until it returns |
| `host_task_request.hpp` | `HostTaskRequest`, a host task as the program hands it over |
| `kept_host_task.hpp` | `KeptHostTask`, which holds the callable and catches what it throws |
| `held_accesses.hpp` | `HeldAccesses`, which orders a command by the accessors of its group |
| `copy_side.hpp` | `CopySide`, one case for each type a copy reads from or writes to |
| `byte_rows.hpp` | `ByteRows`, how the bytes of a block lie inside a larger one |
| `region_fill.hpp` | `RegionFill`, the kernel that fills a block with gaps |
| `failure_handler.hpp` | `FailureHandler`, which hands a queue's failures to the program |
| `queue_request.hpp` | `QueueRequest`, what a program asks of a new queue |
| `queue_access.hpp` | The exported functions that make a queue and give it commands |

## The path of a command

A shortcut of the queue makes a `QueueCommands` with its dependencies and calls `launch` or `fill`
of the direct tier on it, which calls the exported `issue_launch` or `issue_set`. `submit` puts the
command into a `CommandSlot` first and gives it when the command group returns, so a `depends_on`
written after the kernel counts. A slot keeps up to 480 bytes in place and allocates for a larger
kernel object.

A command without work, such as a copy of zero bytes or an empty range, still gets an event, which
ends after its dependencies.

## Barriers

`queue::ext_oneapi_submit_barrier` and `handler::ext_oneapi_barrier` of the oneAPI extension hold
every later command of the queue: without an argument behind all commands before, with a list of
events behind those. An empty list holds nothing. `SYCL_EXT_ONEAPI_ENQUEUE_BARRIER` is 1.

## Semaphores of another interface

`ext_oneapi_wait_external_semaphore` and `ext_oneapi_signal_external_semaphore` of `queue` and
`handler` take turns with Vulkan. They are declared here and defined in
`modules/extension/imported_resources/`, whose header a program includes to call them. Both end in
`QueueCommands::use_semaphore`, which refuses an out-of-order queue with `errc::invalid`, and in the
exported `issue_semaphore`, which reaches the capability of the device's context.

## Graphs

While a graph records the queue (`modules/extension/oneapi_graph/`), the exported functions give a
command to its `QueueRecorder` in place of the device, and the event names a node of the graph. A
host task, a command with accessors, a semaphore, a launch whose groups wait for each other and a
launch of a graph are refused with `errc::invalid`. A queue made with `QueueRequest::only_records`
belongs to a graph and never reaches the device.

`ext_oneapi_graph` of `queue` and `handler` launches a graph. It is declared here and defined in the
extension. It ends in `QueueCommands::launch_graph` and the exported `issue_graph`.

## Times

In a queue with `enable_profiling` the exported functions also return the times of the command
(`source/timed_commands.hpp`), and the event takes them. Such a queue makes two markers and one
small allocation for each command; another queue makes none. A device without
`aspect::queue_profiling` refuses the property with `errc::feature_not_supported`.

## Buffers

An accessor adds its buffer to the `AccessList` of the handler. When the group has returned,
`submit` makes a `HeldAccesses`: it locks the buffers, gives the transfers and adds what the command
waits for. A group without accessors skips that after one comparison. Before a launch, the handler
puts the addresses of the required placeholders into its copy of the kernel object. A kernel that
uses a placeholder nobody required is not detected; a copy or a fill throws `errc::kernel_argument`.

`handler::copy` takes an accessor on one side and an accessor, a pointer or a `std::shared_ptr` on
the other. The bytes go over in their order, so the two sides may have different shapes. The
exported `issue_row_copy` moves them with one strided copy when both sides have equal rows, and
otherwise with a copy for each stretch. The share in a `std::shared_ptr` is given back by a host
task behind the copy, before the queue counts as done.

## Failures

A command the device refuses throws where it is given. A failure found later goes to the queue's
handler, else to the context's, at `wait_and_throw` or `throw_asynchronous`. When there is no
handler, a `FATAL` line is logged and the program ends.

## Host tasks

`handler::host_task` takes a callable without arguments, also one that can only be moved. It runs on
a thread of the library, which never sees an exception: `KeptHostTask` catches it in the program and
hangs it on the `FailureHandler` of the queue, and the program's handler gets it with the next list,
before the failures of commands. The commands behind the task run nevertheless. An exception nobody
asked for before the queue ends is one `ERROR` line.

A host task may use queues and wait for events. A wait for something behind itself throws
`errc::invalid`. A callable that takes an interop handle does not compile yet.

A launch with work-groups throws `errc::nd_range` when a group has no work-item, does not divide the
range or is larger than the device allows. The queue reads that limit once, when it is made. A
kernel whose groups wait for each other also needs them to run at once: more groups than the device
runs at once, or none, throw `errc::nd_range`, and a device that cannot throws
`errc::kernel_not_supported`.

## What a kernel asks for

A kernel type may fix the size of its groups and sub-groups and name aspects it needs
(`modules/direct/commands/`, `KernelNeeds`). Groups it does not take are refused with
`errc::nd_range`, and a device without what it asks for with `errc::kernel_not_supported`. A device
that promises less progress than the kernel asks for is refused with
`errc::feature_not_supported`.

## What a kernel may be

A launch lists its kernel for `sycl::get_kernel_id` (`modules/api/kernel_bundles/`). The fills of
the library itself go through `run_unlisted` and stay out of the list.

A kernel object is trivially copyable. `parallel_for` over a `range` takes a kernel of an `item`, an
`id` or, in one dimension, a number, and over an `nd_range` a kernel of an `nd_item`.

The handler holds a `LocalMemoryPlan`, in which each `local_accessor` takes its place. The kernel
over an `nd_range` gets that memory once per work-group; a kernel without work-groups is refused
with `errc::kernel_argument` once the group has made an accessor with elements.

One or more objects of `sycl::reduction` may stand between the extent and the kernel
(`modules/api/reduction/`). The exported `issue_launch` lends such a kernel memory of its lane,
which the kernels of the lane use one after the other.

`prefetch` and `mem_advise` are hints, and no backend acts on them: they end behind what they depend
on.

The module depends on `access_modes`, `accessors`, `buffers`, `commands`,
`devices`, `event_tickets`, `events`, `exceptions`, `index_space`, `item_shapes`, `kernel_bundles`,
`launch`, `launch_options`, `memory_commands`, `memory_spaces`, `properties`, `reduction`, `status`
and `version`, and its sources on `backend_interface`, `device_info`, `external_resources`, `graph`,
`graph_recording`, `group_progress`, `host_tasks`, `library_boundary`, `logging`, `runtime_root`,
`shared_graphs`, `shared_queue`, `submission` and `usm`.
