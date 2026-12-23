# tests/foundation/fiber

- `test_fiber_set.cpp`: a fiber starts at its first switch and goes on where it was suspended, 260
  stacks keep their locals, a stack holds 64 KiB of frames, every place keeps its rounding mode, and
  a set may end after the thread that ran it.
