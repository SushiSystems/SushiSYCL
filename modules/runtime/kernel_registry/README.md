# kernel_registry

An internal module: the tables that find a kernel by its name and its code for a device.

| Header | Holds |
| --- | --- |
| `kernel_registry.hpp` | `KernelRegistry`, which keeps the device images of the loaded binaries and finds kernels in them |
| `kernel_names.hpp` | `KernelNames`, which lists the kernels of the loaded binaries by the types that name them |

`find(slot, position, context)` returns the handle that launches a kernel on the device at
`position` of the runtime's list. After the first launch on a device the slot holds the handle, and
this path takes no lock. Before that the registry gives the context's `KernelLoader` a `KernelCode`:
the kernel's code in the program itself, which the slot points to, and the images of its source that
hold it. The backend takes the form its device runs, so a new kind of backend changes nothing here.

A kernel without code for the device gets `Status::Unsupported`. The queue logs it when a launch
needs the kernel; a program may also only ask.

`KernelNames::find` prefers a kernel of the source that asks, since two sources may name different
kernels alike in unnamed namespaces.

`add(source, bytes)` and `remove(bytes)` are for binaries that load and unload. Neither calls a
backend. A source is named by an address in its object, so two sources of one program whose kernels
have the same symbol, as two kernels in unnamed namespaces can, each get their own code. `remove`
puts the image aside, and the next look-up unloads its code from the loaders that may hold it. A
binary may be unloaded only after the commands that run its kernels have ended.

Any thread may call the registry.

The module depends on `backend_interface`, `kernel_slots` and `status`, and its source on
`device_image` and `logging`.

The tests are in `tests/runtime/kernel_registry/`.
