# allocation_table

An internal header-only module: `AllocationTable<Block>` in `allocation_table.hpp`, the USM
allocations of one context, found by any address inside them. A backend chooses `Block`, what it
frees an allocation by: a smart pointer for `host`, the driver's own block for a GPU.

- `add` remembers an allocation under its start, and `take` hands it out once, for the call that
  frees it.
- `find` answers what allocation an address lies in, with its start, size and kind.
- `take_any` hands out what is left, one after the other, when a context ends.

Any thread may call it.

The module depends on `backend_interface`.

The tests are in `tests/backend/allocation_table/`.
