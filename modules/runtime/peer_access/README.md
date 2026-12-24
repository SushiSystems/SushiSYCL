# peer_access

An internal module: `PeerAccessCapability`, by which the kernels of one device use the USM of
another one directly.

| Header | Holds |
| --- | --- |
| `peer_access.hpp` | `PeerAccessCapability`, and `PeerReach`, what a device does in the memory of another |

`cuda` and `hip` offer it. `sycl::device` puts it behind `ext_oneapi_can_access_peer`,
`ext_oneapi_enable_peer_access` and `ext_oneapi_disable_peer_access`.

The module depends on `backend_interface` and `status`. The test is in `tests/runtime/peer_access/`.
