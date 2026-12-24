# kernel_slots

The record a binary keeps for each of its kernels. The header is installed, since the front end's
output in a program fills the record and the runtime library reads it.

| Header | Holds |
| --- | --- |
| `kernel_slot.hpp` | `KernelSlot`: the kernel's symbol, its source, its code for the host and one handle per device |

The program fills the first three fields when it is compiled. The handles start as null and belong to
the runtime library: `modules/runtime/kernel_registry/` stores each one there after it has found it,
so the next launch on the same device reads one field. A slot has room for 16 devices; a kernel on a
device behind the sixteenth is looked up at each launch.

The layout of `KernelSlot` is part of the binary interface: a program and the library it runs with
agree on it, and `tests/runtime/kernel_slots/` checks the field offsets.

The module depends on no other one: it names the type of the host's code and leaves it to
`modules/device/target_host/`.
