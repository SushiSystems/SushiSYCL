# tests/backend/cuda

- `test_usable_cuda_code.cpp`: which cubin and which PTX a GPU is given, the best first.
- `test_cuda_driver/test_calls.cpp`: the order of a launch's dimensions, launches whose groups wait
  for each other, the current context, the kinds of memory, the driver's refusals, memory and
  semaphores of Vulkan, and the memory of another device.
- `test_cuda_driver/test_graphs.cpp`: what a graph's launches, copies and sets tell the driver, and
  which of them change in place.
- `test_cuda_backend/test_devices.cpp`: which devices are listed, and none without a driver; what a
  device answers about itself, and that its free memory is asked each time.
- `test_cuda_library.cpp`: the driver of the machine is found, or the reason is told.
- `compile_driver_api.cpp`: the declarations and the signatures match `cuda.h`, where NVIDIA's
  toolkit is installed.
- `test_cuda_backend/test_plugin.cpp`: on the machine's own GPU, the built plugin loads, runs a
  kernel from PTX, copies there and back, and puts a marker on the host's clock. Without a GPU the
  cases are skipped.

`fake_cuda.hpp` holds the driver the small tests speak to; it records its calls and runs nothing.
