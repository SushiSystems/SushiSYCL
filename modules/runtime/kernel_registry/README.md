# kernel_registry

An internal module: the table that finds the code of a kernel for a device.

| Header | Holds |
| --- | --- |
| `kernel_registry.hpp` | `KernelRegistry`, which keeps the device images of the loaded binaries and finds kernels in them |
| `host_kernels.hpp` | `HostKernelCapability`, which a backend offers when it runs the code of the program itself |

`find(slot, position, context)` returns the handle that launches a kernel on the device at `position`
of the runtime's list. After the first launch on a device the slot holds the handle, and this path
takes no lock. Before that the registry looks the kernel up:

- A context that offers `HostKernelCapability` runs the code of the program itself, which the slot
  points to.
- Any other context loads the images of the kernel's binary through its module cache. The first image
  whose code the device accepts wins.

A kernel without code for the device gets `Status::Unsupported`, and one `ERROR` line names it.

`add(binary, bytes)` and `remove(bytes)` are for binaries that load and unload. Neither calls a
backend. `remove` puts the image aside, and the next look-up unloads its code from the module caches
that may hold it. A binary may be unloaded only after the commands that run its kernels have ended.

Any thread may call the registry.

The module depends on `backend_interface`, `kernel_slots`, `status` and `target_host`, and its source
on `device_image` and `logging`.

The tests are in `tests/runtime/kernel_registry/`.
