# tests/direct/launch

- `test_launch.cpp`: a launch runs its kernel once per work-item, copies it, names it and does
  nothing for an empty range. Groups the kernel does not take are refused, and what it asks of the
  device reaches the receiver. It is a kernel source, compiled in C++17 and in C++26.
