# tests/runtime/peer_access

- `compile_peer_access.cpp`: the capability is an interface with a name, and the kinds of access
  have the numbers of the SYCL extension.

`tests/backend/gpu_driver/test_gpu_device/test_peers.cpp` runs the capability over a recorded driver.
