# tests/extension/kernel_properties

- `test_embedded_properties.cpp`: kernels whose properties fix or limit their groups, or name what
  the device must have, run on the host or are refused with the code of the specification. It is a
  kernel source, compiled in C++17 and in C++26.
- `compile_work_group_size.cpp`, `compile_sub_group_size.cpp`, `compile_device_has.cpp`: what each
  property holds and what it asks for.
- `compile_work_item_counts.cpp`: the place of one, two and three numbers in a launch.
