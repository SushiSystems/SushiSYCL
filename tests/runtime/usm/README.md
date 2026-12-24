# tests/runtime/usm

- `test_usm_heap.cpp`: when memory is freed with and without a queue, what happens when it runs out,
  and what a failed queue still does.
- `test_queue_scratch.cpp`: when the shared memory of a queue is allocated, cleared, kept and freed.
- `test_scratch_layout.cpp`: where the counters and the bytes of a borrowed block are.
- `compile_ordered_memory.cpp`: ordered memory is an interface with a name.
- `compile_scratch_block.cpp`: a block points nowhere by itself.

| Helper | Holds |
| --- | --- |
| `counting_ordered_memory.hpp` | Ordered memory that only counts its allocations |
