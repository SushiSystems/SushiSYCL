# kernel_bundles

The kernels of a program as objects: their names, their bundles and what a device says about each.

| Header | Holds |
| --- | --- |
| `kernel_id.hpp` | `kernel_id`, `get_kernel_id<KernelName>()`, `get_kernel_ids()` |
| `kernel_bundle.hpp` | `kernel_bundle<bundle_state::executable>` |
| `find_kernel_bundle.hpp` | `get_kernel_bundle`, `has_kernel_bundle`, `is_compatible` |
| `kernel.hpp` | `kernel`, with `get_info` and `ext_oneapi_get_info` |
| `kernel_queries.hpp` | The questions of `info::kernel_device_specific` |
| `built_in_kernels.hpp` | The question which kernels a device brings along; none does |
| `bundle_state.hpp` | `bundle_state` |
| `register_kernel.hpp` | `register_kernel<Name, Shape, Kernel>()`, by which a launch makes its kernel known |
| `kernel_registration.hpp` | `KernelRegistration`, the object behind it |
| `kernel_access.hpp` | The exported functions |
| `bundle_record.hpp` | What the copies of a bundle share, and which devices it takes |

```cpp
const sycl::kernel_id id = sycl::get_kernel_id<TypedKernel>();
const auto bundle = sycl::get_kernel_bundle<sycl::bundle_state::executable>(context, {device}, {id});
const std::size_t most = bundle.get_kernel(id)
                             .get_info<sycl::info::kernel_device_specific::work_group_size>(device);
```

## How a kernel is found

Each kernel a queue launches has one object that lists it when the binary loads and takes it off
when the binary is unloaded. The list is of names alone: no code is loaded and no device is asked. A
kernel launched under a name is found by the name, and any other by the type the program gave, also
when a reduction wraps it. A lambda without a name has no type to ask for.

A type that is launched unnamed over several kinds of ranges has one kernel for each, and
`get_kernel_id` returns one of them. A name tells them apart.

`get_kernel_id` throws `errc::invalid` for a kernel no queue of the program launches. The compiler
cannot tell, since the launch may be in another source.

## What a bundle holds

`sushisycl++` compiles and links every kernel, so the only bundle is an executable one, and any
other state stops the compiler. `get_kernel_bundle` loads each kernel on each device it was compiled
for. One that runs on none of them throws `errc::invalid`, and so does a device outside the context.

The backend tells what a kernel narrows: the largest work-group its registers leave, the size of its
sub-groups, its private memory. The device answers for the rest.

Not declared are `compile`, `link`, `build`, `join`, the overloads that take a selector, the device
images of a bundle, specialization constants, `info::kernel`, the global size of a kernel and the
sizes it was compiled for.

`kernel::ext_oneapi_get_info` hands its arguments to the descriptor, which an extension defines
(`modules/extension/forward_progress/`).

The module depends on `commands`, `devices`, `exceptions`, `kernel_entry`, `kernel_slots`, `status`
and `version`, and its sources on `backend_interface`, `device_info`, `group_progress`,
`kernel_registry`, `library_boundary`, `logging` and `runtime_root`.

The tests are in `tests/api/kernel_bundles/`.
