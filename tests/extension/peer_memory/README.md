# tests/extension/peer_memory

- `compile_peer_access.cpp`: the numbers of the two kinds of access.
- `test_peer_memory_access.cpp`: two devices of a fake backend open and close their memory, and a
  device never asks for itself or for a device of another backend.
- `test_peer_members.cpp`: the members of `sycl::device` on the host, which has no peers.
