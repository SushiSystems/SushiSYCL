# backend_interface

An internal module: the abstract classes a backend implements, one role each. The runtime above and
the plugins below include them, and neither includes the other.

| Header | Holds |
| --- | --- |
| `backend.hpp` | `Backend`, which finds the platforms, and `Platform` |
| `device.hpp` | `Device`, which answers queries and opens a context, and `ask()` for a typed answer |
| `device_flag.hpp` | `ask_flag()`, a yes or no about a device, also where the runtime knows it in place of the backend |
| `context.hpp` | `Context`, which creates streams and markers and hands out capabilities |
| `stream.hpp` | `Stream`, one in-order lane of commands, and `SetPattern` |
| `backend_object.hpp` | `BackendObject`, the base of what a backend makes and gets back, and its `as_own()` |
| `own_object.hpp`, `class_key.hpp` | `OwnObject`, through which a backend's class implements such an interface, and the key it tells |
| `kernel_launch.hpp`, `strided_copy.hpp` | What a launch and a copy of rows need |
| `group_limits.hpp` | `GroupLimits`, how large a device's work-groups may be, and `has_fitting_groups()` |
| `marker.hpp` | `Marker`, a point in a stream's order |
| `memory.hpp` | `Memory`, which allocates USM and tells what a pointer is |
| `kernel_loader.hpp` | `KernelCode`, every form in which a program carries a kernel, and `KernelLoader`, which makes the form its device runs ready and describes a kernel |
| `module_cache.hpp` | `ModuleCache`, the loader of a backend that runs device images alone |
| `plugin_entry.hpp` | `K_PLUGIN_ABI_VERSION` and the function a plugin exports |

A feature only some backends have is an abstract class of its own with its name in
`K_CAPABILITY_NAME`. `context.capability<T>()` returns it, or null.

A backend gets its own objects back through the interfaces: `Stream::wait_for` takes a `Marker`, and
a capability takes a `Stream`. Such an interface derives from `BackendObject`, and a backend's class
implements it through `OwnObject`:

```cpp
class GpuMarker final : public Runtime::OwnObject<GpuMarker, Runtime::Marker>
```

Source: `modules/backend/gpu_driver/source/gpu_marker.hpp`

`marker.as_own<GpuMarker>()` then returns the marker as its own class. An object of another class, or
of the same class in another plugin, gives `Status::ForeignObject`, so a backend never reads an
object it did not make.

## Writing a plugin

A plugin is a shared library named `sushisycl_backend_<name>` that exports one function:

```cpp
extern "C" SUSHISYCL_API std::uint32_t sushisycl_backend_entry(
    std::uint32_t abi_version, SushiSYCL::Runtime::Backend** backend);
```

It returns `K_PLUGIN_ABI_VERSION`. When `abi_version` is the same number it also puts a new backend
into `backend`, and otherwise null. Any change to a header of this module, or to a type it uses,
raises the number. The interfaces pass standard library types, so a plugin and the runtime come from
one build, with one compiler and one build type.

`cmake/SushiSYCLPlugin.cmake` builds a plugin from an internal module of the `backend` tier.

The module depends on `status`, `device_image` and `device_info`.

The tests are in `tests/runtime/backend_interface/`.
