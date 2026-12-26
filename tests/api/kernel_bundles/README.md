# tests/api/kernel_bundles

- `test_kernel_registration.cpp`, `test_register_kernel.cpp`: a launched kernel is listed before the
  program starts, under its name or the type the program gave, and until its registration ends.
- `test_kernel_access.cpp`: the exported functions, with short rooms, unknown names and a kernel no
  device has code for; the device fills what the backend leaves out.
- `test_kernel_id.cpp`, `test_kernel.cpp`, `test_kernel_bundle.cpp`, `test_find_kernel_bundle.cpp`:
  the classes and functions of SYCL on the host device.
- `test_bundle_record.cpp`: which devices and kernels a bundle takes.
- `test_built_in_kernels.cpp`: the host has no kernel of its own.
- `compile_kernel_queries.cpp`, `compile_bundle_state.cpp`: what each question reads, and the
  enumerators.

`host_only_kernel.hpp` and `listed_kernels.hpp` hold the kernels: the first builds their records by
hand, the second registers them as a queue does. The medium tests load the host backend.
