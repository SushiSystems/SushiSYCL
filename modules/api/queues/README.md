# queues

`sycl::queue` and `sycl::handler`: how a program gives commands.

| Header | Holds |
| --- | --- |
| `queue.hpp` | `sycl::queue`, with its shortcuts for kernels, copies and fills |
| `handler.hpp` | `sycl::handler`, which takes the one command of a command group |
| `queue_properties.hpp` | `property::queue::in_order` |
| `queue_commands.hpp` | `QueueCommands`, which gives one command and returns its event |
| `command_slot.hpp` | `CommandSlot`, where a command group keeps its command until it returns |
| `host_task_request.hpp` | `HostTaskRequest`, a host task as the program hands it over |
| `kept_host_task.hpp` | `KeptHostTask`, which holds the callable and catches what it throws |
| `failure_handler.hpp` | `FailureHandler`, which hands a queue's failures to the program |
| `queue_access.hpp` | The exported functions that make a queue and give it commands |

## The path of a command

A shortcut of the queue makes a `QueueCommands` with its dependencies and calls `launch` or `fill`
of the direct tier on it, which calls the exported `issue_launch` or `issue_set`. `submit` puts the
command into a `CommandSlot` first and gives it when the command group returns, so a `depends_on`
written after the kernel counts. A slot keeps up to 480 bytes in place and allocates for a larger
kernel object.

A command without work, such as a copy of zero bytes or an empty range, still gets an event, which
ends after its dependencies.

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
range or is larger than the device allows. The queue reads that limit once, when it is made.

## What a kernel may be

A kernel object is trivially copyable. `parallel_for` over a `range` takes a kernel of an `item`, an
`id` or, in one dimension, a number, and over an `nd_range` a kernel of an `nd_item`.

The handler holds a `LocalMemoryPlan`, in which each `local_accessor` takes its place. The kernel
over an `nd_range` gets that memory once per work-group; a kernel without work-groups is refused
with `errc::kernel_argument` once the group has made an accessor with elements.

One or more objects of `sycl::reduction` may stand between the extent and the kernel
(`modules/api/reduction/`). The exported `issue_launch` lends such a kernel memory of its lane, which
the kernels of the lane use one after the other.

The two USM hints, `sycl::accessor` and kernel bundles are not declared yet.

The module depends on `commands`, `devices`, `event_tickets`, `events`, `exceptions`, `index_space`,
`item_shapes`, `launch`, `launch_options`, `memory_commands`, `memory_spaces`, `properties`,
`reduction`, `status` and `version`, and its sources on `backend_interface`, `device_info`,
`library_boundary`, `logging`, `runtime_root`, `shared_queue`, `submission` and `usm`.
