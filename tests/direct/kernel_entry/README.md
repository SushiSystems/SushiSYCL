# tests/direct/kernel_entry

- `test_kernel_entry.cpp`: what the front end hands to the receiver of a launch.
- `test_kernel_slot_of.cpp`: each kernel has one slot, with its symbol and the host's code.
- `test_launch_argument.cpp`: the shape gives the kernel its index.
- `compile_front_end.cpp`: a source without `-fsycl` compiles no kernels.

The first two are kernel sources: `sushisycl++` compiles them in C++17 and in C++26.
