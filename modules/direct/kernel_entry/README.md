# kernel_entry

The one place where the front end's contract meets the runtime: the function clang turns into a
kernel, and the slot that names the kernel to the library.

| Header | Holds |
| --- | --- |
| `kernel_entry.hpp` | `KernelEntry`, with the entry point and the `sycl_kernel_launch` the front end calls in its place |
| `kernel_slot_of.hpp` | `kernel_slot_of<Name, Argument>`, the slot of a kernel in the binary that launches it |
| `launch_argument.hpp` | `LaunchArgument`, the one parameter of every kernel: a shape and the kernel object |
| `front_end.hpp` | `SUSHISYCL_COMPILES_KERNELS`, 1 in a source `sushisycl++` compiles with `-fsycl` |

clang replaces the body of a function marked `[[clang::sycl_kernel_entry_point(Name)]]` with a call
of `sycl_kernel_launch<Name>(symbol, argument)`. `KernelEntry` fills the launch request there and
passes it to the receiver through a plain function pointer: the front end allows one entry point per
kernel name, and a kernel may be launched through several receivers.

The slot and the address that names its binary have hidden visibility, so two binaries that contain
the same kernel keep a slot each.

A source compiled by any other compiler sees `LaunchArgument` alone. The device pass is refused with
one line, since kernels are compiled for the host target only.

The module depends on `commands`, `kernel_slots`, `status`, `target_contract` and `target_host`.

`docs/design/COMPILATION/README.md` holds the contract with the front end. The tests are in
`tests/direct/kernel_entry/`.
