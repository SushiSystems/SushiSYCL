# tests/backend/hip

- `test_usable_hip_code.cpp`: a code object is given to its own architecture and to no other.
- `test_hip_driver/test_calls.cpp`: the order of a launch's dimensions, how its options end,
  launches whose groups wait for each other, the current device, the kinds of memory, HIP's
  refusals, memory and semaphores of Vulkan, and the memory of another device.
- `test_hip_driver/test_graphs.cpp`: what a graph's launches, copies and sets tell HIP, and which of
  them change in place.
- `test_hip_backend/test_devices.cpp`: which devices are listed, and none without HIP or with waves
  of 64; what a device answers about itself.
- `test_hip_library.cpp`: HIP is found on the machine, or the reason is told.
- `compile_driver_api.cpp`: the declarations and the signatures match HIP's header, where ROCm is
  installed.
- `test_hip_backend/test_plugin.cpp`: on the machine's own GPU, the built plugin loads, copies there
  and back, and puts a marker on the host's clock. Without a GPU the cases are skipped.

`fake_hip.hpp` holds the runtime the small tests speak to; it records its calls and runs nothing.
