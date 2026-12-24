# tests/backend/level_zero

- `test_level_zero_backend/test_devices.cpp`: which devices are listed and what they answer, and
  none without the loader or with a driver older than 1.7.
- `test_level_zero_backend/test_streams.cpp`: the order of a launch's dimensions, launches whose
  groups wait for each other, the argument for local memory, the pitches of rows, and what is told
  when the driver refuses code or memory.
- `test_level_zero_backend/test_imports.cpp`: memory of Vulkan is allocated once and mapped in
  parts, a semaphore is waited for and signalled with its value, and a driver without the extension
  offers none.
- `test_level_zero_backend/test_graphs.cpp`: a graph is a list that is filled once and given with
  one call, a launch beside a running one takes another list, and a driver without the extension
  offers no graphs.
- `test_level_zero_backend/test_markers.cpp`: events are used again, and never while a stream may
  still wait for one; times across the end of the timer.
- `test_usable_spirv.cpp`: the SPIR-V of an image is found and other code is left out.
- `test_level_zero_library.cpp`: the loader is found on the machine, or the reason is told.
- `compile_level_zero_status.cpp`: what results mean.
- `compile_driver_api.cpp`: the declarations and the signatures match `ze_api.h`, where the header
  is installed.
- `test_level_zero_backend/test_plugin.cpp`: on the machine's own GPU, the built plugin loads,
  copies there and back, and puts a marker on the host's clock. Without a GPU the cases are skipped.

`fake_level_zero.hpp` holds the driver the small tests speak to; it records its calls and runs
nothing.
