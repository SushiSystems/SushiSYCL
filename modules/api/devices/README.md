# devices

Platforms, devices, contexts and selectors.

| Header | Holds |
| --- | --- |
| `device.hpp`, `platform.hpp`, `context.hpp` | The three classes of SYCL |
| `device_queries.hpp`, `memory_queries.hpp`, `vector_queries.hpp`, `float_queries.hpp` | The questions `device::get_info` answers |
| `image_queries.hpp`, `partition_queries.hpp` | The questions about what no device has: images and parts |
| `device_question.hpp` | What a question is built from |
| `aspect.hpp`, `device_type.hpp`, `backend.hpp` | The enumerations a program names features, kinds and backends with |
| `device_selector.hpp` | `default_selector_v`, `gpu_selector_v`, `cpu_selector_v`, `accelerator_selector_v` and `aspect_selector` |
| `device_access.hpp` | The exported functions behind them |
| `text_reading.hpp` | `read_text`, which takes a text of any length from the library |
| `context_access.hpp` | `ContextAccess`, what the queues read from a context |

A `sycl::device` is a handle of the runtime's device, which lives as long as the process. A
`sycl::platform` is the number of a platform. Copies of a `sycl::context` share its devices and its
handler, and only copies are equal.

## Adding a question

A question to a device is a type of its own, with the name the backend answers to:

```cpp
struct name : TextQuestion<name>
{
    static constexpr const char* K_QUERY = "name";
};
```

`TextQuestion`, `NumberQuestion`, `FlagQuestion` and `ListQuestion` read the answer.
`device::get_info` takes any such type and stays as it is. A question the backend has no answer to
throws `errc::invalid`.

`aspect::cpu`, `aspect::gpu` and `aspect::accelerator` follow from the kind of the device, and
`aspect::ext_oneapi_graph` and `aspect::ext_oneapi_limited_graph` hold on every device. The runtime
answers these five (`modules/runtime/backend_interface/`, `ask_flag`), a backend the others.

The aspects named `ext_intel_*` say which questions of `modules/extension/intel_descriptors/` a
device answers. `device::ext_oneapi_architecture_is` is declared here and defined in
`modules/extension/architectures/`, whose header a program includes to call it. The members for the
memory of another device, such as `device::ext_oneapi_enable_peer_access`, are defined in
`modules/extension/peer_memory/` in the same way.

The preferred width of a vector is the native one on every device. On a GPU it is 1, because a work-item
computes with one number and the GPU widens over the sub-group.

No device has `aspect::image`, so every limit of images is 0. No device can be split: it lists no
way to, `create_sub_devices` throws `errc::feature_not_supported`, and `parent_device` throws
`errc::invalid`. `kernel_bundles` answers the question about built-in kernels.

The descriptors SYCL 2020 deprecated are not declared, such as the one that asks for image support;
`host_unified_memory` is, because sushiruntime asks it.

`half` on the host is computed as `float` and rounded, so `half_fp_config` names no `fma` there. A
CPU does not say whether its memory corrects errors, and `error_correction_support` is false.

The module depends on `atomics`, `exceptions`, `index_space`, `properties`, `status` and `version`,
and its source on `backend_interface`, `device_info`, `library_boundary` and `runtime_root`.
