# kernel_slots

What a program and the runtime library say to each other about a kernel. The headers are installed,
since the front end's output in a program fills the records and the library reads them.

| Header | Holds |
| --- | --- |
| `kernel_slot.hpp` | `KernelSlot`: the kernel's symbol, its source, its code for the host and one handle per device |
| `named_kernel.hpp` | `NamedKernel`: the type a program names a kernel with, and its slot |
| `kernel_facts.hpp` | `KernelFacts`: how a kernel runs on a device |

The program fills the first three fields of a slot when it is compiled. The handles start as null
and belong to the runtime library: `modules/runtime/kernel_registry/` stores each one there after it
has found it, so the next launch on the same device reads one field. A slot has room for 16 devices;
a kernel on a device behind the sixteenth is looked up at each launch.

The layout of `KernelSlot` is part of the binary interface: a program and the library it runs with
agree on it, and `tests/runtime/kernel_slots/` checks the field offsets.

The module depends on no other one: it names the type of the host's code and leaves it to
`modules/device/target_host/`.
