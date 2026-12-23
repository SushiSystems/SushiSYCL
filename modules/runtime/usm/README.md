# usm

An internal module: unified shared memory of one context, allocated and freed at once or in the
order of a queue.

- `SushiSYCL/usm/usm_heap.hpp`: `UsmHeap`. `allocate()` and `release()` act at once.
  `allocate_on()` and `release_on()` act as commands of a queue. `describe()` tells which allocation
  a pointer lies in.
- `SushiSYCL/usm/ordered_memory.hpp`: `OrderedMemoryCapability`, for backends whose streams
  allocate and free device memory in their own order.

## Freeing behind a queue

With the capability, `release_on()` gives the free of device memory to the stream. Without it, and
for host and shared memory, the heap marks the queue, notes the free down and carries it out once the
mark is reached. It looks at these notes in `collect()` and before every allocation. The layer that
drains a queue calls `collect()`, since a queue does not know the heap.

An allocation that finds no memory waits for the noted frees, carries them out and tries once more.
When a queue can give no mark, `release_on()` logs one `WARN` line and waits for the queue. The heap's
destructor waits for the frees still to come.

A free runs also on a queue that has failed; an allocation does not.

Any thread may call the heap; a call that takes a queue counts as a call of that queue. The heap keeps
no table of its allocations: `describe()` asks the backend.

The module depends on `backend_interface`, `status`, `submission` and `logging`.

The tests are in `tests/runtime/usm/`.
