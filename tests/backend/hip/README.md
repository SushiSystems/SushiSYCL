# tests/backend/hip

- `test_usable_hip_code.cpp`: a GPU gets the code objects of its own architecture first and those of
  its generic architecture after them, and no other.
- `test_hip_driver/test_calls.cpp`: what is HIP's own in a launch and a copy of rows; the current
  device, a device HIP refuses, the memory of another device, and semaphores only where the device
  lists them.
- `test_hip_driver/test_graphs.cpp`: what a graph's copies and sets tell HIP, and which of them
  change in place.
- `test_hip_driver/test_tickets.cpp`: a wait that HIP ends well without its ticket tells that the
  device is lost, and one with the ticket ends well; which word a ticket goes to.
- `test_hip_backend/test_devices.cpp`: which devices are listed, and none without HIP or with waves
  of 64; what a device answers about itself, shared memory without managed pages included.
- `test_hip_backend/test_semaphores_linux.cpp`, `test_hip_backend/test_semaphores_windows.cpp`: no
  semaphore on Linux and binary ones on Windows, each compiled to nothing on the other.
- `test_hip_library.cpp`: HIP is found on the machine, or the reason is told.
- `compile_driver_api.cpp`: the declarations and the signatures match HIP's header, where ROCm is
  installed.
- `test_hip_backend/test_plugin.cpp`: on the machine's own GPU, the built plugin loads, copies there
  and back, and puts a marker on the host's clock. Without a GPU the cases are skipped.

`fake_hip.hpp` holds the runtime the small tests speak to; it records its calls and runs nothing.
The calls HIP shares with CUDA are tested in `tests/backend/cuda_interface/`.
