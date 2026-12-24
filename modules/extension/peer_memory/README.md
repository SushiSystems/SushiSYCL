# peer_memory

The oneAPI extension for peer access: kernels of one device use the USM of another directly.

| Header | Holds |
| --- | --- |
| `peer_access.hpp` | `sycl::ext::oneapi::peer_access`: `access_supported`, `atomics_supported` |
| `peer_members.hpp` | The members `ext_oneapi_can_access_peer`, `ext_oneapi_enable_peer_access` and `ext_oneapi_disable_peer_access` of `sycl::device`, and the macro `SYCL_EXT_ONEAPI_PEER_ACCESS` |
| `peer_memory_access.hpp` | The exported functions behind them |

```cpp
const std::vector<sycl::device> gpus = sycl::device::get_devices(sycl::info::device_type::gpu);
if (gpus.size() > 1 && gpus[0].ext_oneapi_can_access_peer(gpus[1]))
{
    gpus[0].ext_oneapi_enable_peer_access(gpus[1]);
}
```

NVIDIA's and AMD's devices answer from their driver, which needs a direct path between two GPUs. A
device is no peer of itself or of another backend's device, and Intel's GPUs offer no peers here.
Access opens in one direction and stays open until it is closed; opening twice, or closing what is
not open, throws `errc::invalid`.

The module depends on `devices`, `exceptions`, `status` and `version`, and its source on
`backend_interface`, `library_boundary`, `peer_access` and `runtime_root`. The tests are in
`tests/extension/peer_memory/`.
