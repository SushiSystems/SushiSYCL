# tests/runtime/usm

- `test_usm_heap.cpp`: when memory is freed with and without a queue, what happens when it runs out,
  and what a failed queue still does.
- `compile_ordered_memory.cpp`: ordered memory is an interface with a name.

| Helper | Holds |
| --- | --- |
| `counting_context.hpp` | A context that counts its allocations, with ordered memory or without |
