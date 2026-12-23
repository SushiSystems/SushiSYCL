# queues

`sycl::queue` and `sycl::handler`: how a program gives commands.

| Header | Holds |
| --- | --- |
| `queue.hpp` | `sycl::queue`, with its shortcuts for kernels, copies and fills |
| `handler.hpp` | `sycl::handler`, which takes the one command of a command group |
| `queue_properties.hpp` | `property::queue::in_order` |
| `queue_commands.hpp` | `QueueCommands`, which gives one command and returns its event |
| `command_slot.hpp` | `CommandSlot`, where a command group keeps its command until it returns |
| `item_shape.hpp`, `single_task_shape.hpp` | The shapes of `parallel_for` and `single_task` |
| `failure_handler.hpp` | `FailureHandler`, which hands a queue's failures to the program |
| `queue_access.hpp` | The exported functions that make a queue and give it commands |

## The path of a command

A shortcut of the queue makes a `QueueCommands` with its dependencies and calls `launch` or `fill` of
the direct tier on it, which calls the exported `issue_launch` or `issue_set`. `submit` puts the
command into a `CommandSlot` first and gives it when the command group returns, so a `depends_on`
written after the kernel counts. A slot keeps up to 480 bytes in place and allocates for a larger
kernel object.

A command without work, such as a copy of zero bytes or an empty range, still gets an event, which
ends after its dependencies.

## Failures

A command the device refuses throws where it is given. A failure found later goes to the queue's
handler, else to the context's, at `wait_and_throw` or `throw_asynchronous`. When there is no handler,
a `FATAL` line is logged and the program ends.

## What a kernel may be

A kernel object is trivially copyable. `parallel_for` takes a kernel over an `item`, an `id` or, in one
dimension, a number. Launches with work-groups, host tasks, the two USM hints, accessors and kernel
bundles are not declared yet.

The module depends on `commands`, `devices`, `event_tickets`, `events`, `exceptions`, `index_space`,
`launch`, `memory_commands`, `properties`, `status` and `version`, and its sources on
`backend_interface`, `library_boundary`, `logging`, `runtime_root`, `shared_queue` and `submission`.
