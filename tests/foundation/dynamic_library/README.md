# tests/foundation/dynamic_library

- `test_dynamic_library.cpp`: a library is loaded by its path and gives its function; a missing symbol
  is null, a missing file has a reason, and a bare name is not looked for beside the program.
- `test_library_location.cpp`: the library around an address is found, an address on the stack has
  none, and a pinned library outlives its last reference.

| Helper | Holds |
| --- | --- |
| `loadable_library.cpp` | The source of the two libraries these tests load, one of which gets pinned |
