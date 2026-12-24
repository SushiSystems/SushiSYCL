# tests/direct/kernel_entry

- `test_kernel_entry.cpp`: what the front end hands to the receiver of a launch.
- `test_kernel_slot_of.cpp`: each kernel has one slot, with its symbol and the host's code.
- `test_range_item.cpp`: the number of a work-item turns into the indices of a line, a plane and a
  volume, and a number past the end runs nothing.
- `test_group_item.cpp`: a group the device counts in three dimensions keeps its indices, and the
  number of one it counts in one dimension turns into them.
- `compile_device_invoker.cpp`: a device pass for each GPU compiles a launch over a range, one with
  work-groups and one of a kernel that fixes its sizes.
- `compile_kernel_name.cpp`: a kernel without a name is named by its argument.
- `compile_source_anchor.cpp`: the anchor's address is a constant.
- `test_launch_argument.cpp`: the shape gives the kernel its index.
- `compile_front_end.cpp`: a source without `-fsycl` compiles no kernels.

The first two are kernel sources: `sushisycl++` compiles them in C++17 and in C++26.
